#!/usr/bin/env bash
#
# pre-commit.sh: all local git hook checks of this repo.
#
# Called by the hooks in .githooks/. Enable once per clone with:
#
#   git config core.hooksPath .githooks
#
# Modes:
#   pre-commit.sh                      pre-commit hook (.githooks/pre-commit)
#   pre-commit.sh commit-msg <file>    commit-msg hook (.githooks/commit-msg)
#
# Add a check:
#   1. define a function check_<name>() below (return 0 = passed)
#   2. add its name to CHECKS
#
# Skip single checks (emergencies only):
#   SKIP=gitleaks git commit ...

# No -e on purpose: every check runs and reports, the exit code is collected at the end.
set -uo pipefail

MODE="${1:-pre-commit}"
MSG_FILE=""
if [[ "$MODE" == "commit-msg" ]]; then
  MSG_FILE="${2:-}"
  # make a relative path absolute before changing into the repo root
  case "$MSG_FILE" in
    /*) ;;
    "") ;;
    *) MSG_FILE="$PWD/$MSG_FILE" ;;
  esac
fi

if ! REPO_ROOT="$(git rev-parse --show-toplevel 2>/dev/null)"; then
  echo "pre-commit.sh: must run inside a git repo" >&2
  exit 1
fi
cd "$REPO_ROOT" || exit 1

# Pinned version for the gitleaks auto-install (see install_gitleaks).
GITLEAKS_VERSION="8.30.1"
# Commit style "<topic>: <description>", e.g. "backlight: add night mode" or
# "deploy(kiosk): fix mount". Merge, fixup! and squash! commits are exempt.
COMMIT_MSG_PATTERN='^[A-Za-z][A-Za-z0-9_-]*(\([A-Za-z0-9_./-]+\))?: .+'
# Forbidden in prose (markdown outside code fences): the semicolon (except as
# part of an HTML entity such as &amp;), every non-ASCII character except
# letters with diacritics and the section sign, and entities that render to
# such characters (named dash, arrow and quote entities).
TYPO_PATTERN='(?<!&[A-Za-z0-9#]{1,10});|[^\x00-\x7F\x{00A7}\x{00C0}-\x{00D6}\x{00D8}-\x{00F6}\x{00F8}-\x{00FF}]|&(?i:mdash|ndash|rarr|hellip|lsquo|rsquo|ldquo|rdquo|nbsp);'
# Same without the semicolon ban, for source files (code, scripts, configs),
# comments included: only ASCII plus letters with diacritics.
CODE_TYPO_PATTERN='[^\x00-\x7F\x{00A7}\x{00C0}-\x{00D6}\x{00D8}-\x{00F6}\x{00F8}-\x{00FF}]|&(?i:mdash|ndash|rarr|hellip|lsquo|rsquo|ldquo|rdquo|nbsp);'
# Files that are not ours (third-party license texts, fonts) or not text.
THIRD_PARTY_RE='^(LICENSE.*|app/fonts/.*|.*\.(png|jpg|ico|wav|ogg|mp3|ttf|json))$'
# Repo-local directory for auto-installed tools (gitignored via .bin/).
LOCAL_BIN="$REPO_ROOT/.bin"
# IP and digest patterns for check_no_remote_ips and check_docker_digests.
# IPv6 only compressed (with ::), MAC addresses contain no :: and do not
# match. The IPv6 pattern is word-bounded so C++ scopes (Foo::bar) are no hit. IPv4 candidates are validated octet by octet in awk.
IPV4_RE='([0-9]{1,3}\.){3}[0-9]{1,3}(/[0-9]{1,2})?'
IPV6_RE='(?<![0-9A-Za-z_:])[0-9A-Fa-f:]*::[0-9A-Fa-f:]*(?![0-9A-Za-z_])'
DIGEST_RE='sha256:[0-9A-Fa-f]+'

FAILED_CHECKS=()

# Staged files (added, copied, modified, renamed), NUL-safe, minus third party.
staged_files() {
  git diff --cached --name-only --diff-filter=ACMR \
    | grep -Ev "$THIRD_PARTY_RE" || true
}

# ---------------------------------------------------------------------------
# gitleaks: scans the staged changes for secrets
# ---------------------------------------------------------------------------

gitleaks_bin() {
  if [[ -n "${GITLEAKS_BIN:-}" ]]; then
    [[ -x "$GITLEAKS_BIN" ]] || return 1
    echo "$GITLEAKS_BIN"
  elif command -v gitleaks >/dev/null 2>&1; then
    command -v gitleaks
  elif [[ -x "$LOCAL_BIN/gitleaks" ]]; then
    echo "$LOCAL_BIN/gitleaks"
  else
    return 1
  fi
}

install_gitleaks() {
  local os arch base tarball sumfile tmp
  os="linux"
  case "$(uname -m)" in
    x86_64)  arch="x64" ;;
    aarch64) arch="arm64" ;;
    *) echo "    unsupported architecture: $(uname -m)" >&2; return 1 ;;
  esac
  base="https://github.com/gitleaks/gitleaks/releases/download/v${GITLEAKS_VERSION}"
  tarball="gitleaks_${GITLEAKS_VERSION}_${os}_${arch}.tar.gz"
  sumfile="gitleaks_${GITLEAKS_VERSION}_checksums.txt"
  tmp="$(mktemp -d)"

  if ! curl -fsSL "$base/$tarball" -o "$tmp/$tarball" \
     || ! curl -fsSL "$base/$sumfile" -o "$tmp/$sumfile"; then
    echo "    download of gitleaks v${GITLEAKS_VERSION} failed" >&2
    rm -rf "$tmp"
    return 1
  fi

  if ! (cd "$tmp" && awk -v f="$tarball" '$2 == f' "$sumfile" | sha256sum -c - >/dev/null); then
    echo "    sha256 checksum mismatch for $tarball" >&2
    rm -rf "$tmp"
    return 1
  fi

  mkdir -p "$LOCAL_BIN"
  if ! tar -xzf "$tmp/$tarball" -C "$LOCAL_BIN" gitleaks; then
    rm -rf "$tmp"
    return 1
  fi
  chmod +x "$LOCAL_BIN/gitleaks"
  rm -rf "$tmp"
  echo "    installed: $LOCAL_BIN/gitleaks (v${GITLEAKS_VERSION}, sha256 verified)"
}

check_gitleaks() {
  local bin
  if ! bin="$(gitleaks_bin)"; then
    echo "  gitleaks not found, auto-install into .bin/ ..."
    install_gitleaks || return 1
    bin="$LOCAL_BIN/gitleaks"
  fi
  if git diff --cached --quiet; then
    echo "  nothing staged, scan skipped"
    return 0
  fi
  # --staged: only the staged diff is scanned, --redact: secrets are not
  # printed, --verbose: show rule, file and line of a finding.
  "$bin" protect --staged --redact --no-banner --verbose
}

# ---------------------------------------------------------------------------
# commit_msg: first line of the commit message against COMMIT_MSG_PATTERN
# ---------------------------------------------------------------------------

check_commit_msg() {
  if [[ -z "$MSG_FILE" || ! -f "$MSG_FILE" ]]; then
    echo "  no commit message file given (usage: pre-commit.sh commit-msg <file>)" >&2
    return 1
  fi
  local first
  first="$(head -n1 "$MSG_FILE" | tr -d '\r')"
  case "$first" in
    "Merge "*|"fixup! "*|"squash! "*)
      echo "  exempt: $first"
      return 0
      ;;
  esac
  if [[ -z "${first//[[:space:]]/}" ]]; then
    echo "  empty commit message" >&2
    return 1
  fi
  if [[ "$first" =~ $COMMIT_MSG_PATTERN ]]; then
    return 0
  fi
  {
    echo "  commit message violates the style:"
    echo "    '$first'"
    echo "  expected: '<topic>: <description>', e.g. 'backlight: add night mode'"
  } >&2
  return 1
}

# ---------------------------------------------------------------------------
# typography: no semicolons in prose and no non-ASCII characters anywhere
# (except letters with diacritics and the section sign). Markdown is prose
# (code fences are skipped, shell semicolons are legitimate there), every
# other text file is checked with the code pattern, comments included.
# ---------------------------------------------------------------------------

check_typography() {
  local f out grc pat hits=0
  if git diff --cached --quiet; then
    echo "  nothing staged, scan skipped"
    return 0
  fi
  # NUL-separated so odd file names survive. grep rc 0 = hit, 1 = clean,
  # >= 2 = error (e.g. no PCRE support): fail closed, never pass silently.
  while IFS= read -r -d '' f; do
    [[ "$f" =~ $THIRD_PARTY_RE ]] && continue
    pat="$CODE_TYPO_PATTERN"
    [[ "$f" == *.md ]] && pat="$TYPO_PATTERN"
    if [[ "$f" == *.md ]]; then
      out="$(set -o pipefail; git show ":$f" | LC_ALL=C.UTF-8 awk '
               /^[[:space:]]*(```|~~~)/ { fence = !fence; next }
               !fence
             ' | LC_ALL=C.UTF-8 grep -nP -I "$pat")"
    else
      out="$(set -o pipefail; git show ":$f" | LC_ALL=C.UTF-8 grep -nP -I "$pat")"
    fi
    grc=$?
    if ((grc >= 2)); then
      echo "  $f: grep error (rc $grc), check fails closed, verify grep -P support" >&2
      hits=1
    elif [[ -n "$out" ]]; then
      printf '%s\n' "$out" | F="$f" awk '{ print ENVIRON["F"] ":" $0 }'
      hits=1
    fi
  done < <(git diff --cached --name-only --diff-filter=ACMR -z)
  if ((hits)); then
    {
      echo "  forbidden: semicolons in markdown prose, non-ASCII in text and code (comments included)."
      echo "  allowed: ASCII, letters with diacritics and the section sign"
    } >&2
    return 1
  fi
  return 0
}

# ---------------------------------------------------------------------------
# local_only: paths that match .gitignore must never be committed, a stray
# `git add -f` is caught here. Only NEW files (diff-filter=A) are checked so
# already tracked files are not blocked by later ignore rules.
# ---------------------------------------------------------------------------

check_local_only() {
  local f leaked=0
  if git diff --cached --quiet; then
    echo "  nothing staged, check skipped"
    return 0
  fi
  # --no-index: otherwise check-ignore skips freshly staged (add -f) files.
  while IFS= read -r -d '' f; do
    echo "  ignored path (local only, secret or artifact) must not be committed: $f" >&2
    leaked=1
  done < <(git diff --cached --name-only --diff-filter=A -z \
             | git check-ignore -z --no-index --stdin || true)
  return "$leaked"
}

# ---------------------------------------------------------------------------
# no_remote_ips: IP addresses in staged files must not point at a foreign
# host. Allowed: loopback (127.0.0.0/8, ::1) and wildcards (0.0.0.0/0,
# 0.0.0.0, ::). No cluster or infrastructure IP in a public repo.
# ---------------------------------------------------------------------------

check_no_remote_ips() {
  local files f out bad=0
  if git diff --cached --quiet; then
    echo "  nothing staged, scan skipped"
    return 0
  fi
  files="$(staged_files)"
  if [[ -z "$files" ]]; then
    echo "  no staged files"
    return 0
  fi
  while IFS= read -r f; do
    out="$(git show ":$f" 2>/dev/null | { grep -InEo "$IPV4_RE"; grep -InoP "$IPV6_RE"; } | LC_ALL=C awk -v f="$f" '
      {
      if (!match($0, /^[0-9]+:/)) next
      line = substr($0, 1, RLENGTH - 1)
      tok = substr($0, RLENGTH + 1)
      ip = tok
      sub(/\/.*$/, "", ip)
      ok = 0
      if (index(tok, "::") > 0) {
        if (ip == "::1" || ip == "::") ok = 1
      } else {
        n = split(ip, o, ".")
        valid = (n == 4)
        for (i = 1; i <= 4; i++) if (o[i] !~ /^[0-9]+$/ || o[i] + 0 > 255) valid = 0
        if (!valid) ok = 1
        if (valid && (o[1] == 127 || ip == "0.0.0.0")) ok = 1
      }
      if (!ok) { printf "%s:%s: %s\n", f, line, tok; bad = 1 }
      }
      END { exit bad }
    ')"
    if [[ -n "$out" ]]; then
      echo "$out"
      bad=1
    fi
  done <<< "$files"
  if ((bad)); then
    {
      echo "  forbidden: IP addresses except loopback (127.0.0.0/8, ::1) and wildcards (0.0.0.0/0, ::)"
      echo "  reason: no cluster or infrastructure IP in a public repo"
    } >&2
    return 1
  fi
  return 0
}

# ---------------------------------------------------------------------------
# docker_digests: pinned image digests (@sha256:...) need exactly 64 hex
# characters, otherwise buildx fails with "invalid checksum digest length".
# ---------------------------------------------------------------------------

check_docker_digests() {
  local files f out bad=0
  if git diff --cached --quiet; then
    echo "  nothing staged, scan skipped"
    return 0
  fi
  files="$(staged_files)"
  if [[ -z "$files" ]]; then
    echo "  no staged files"
    return 0
  fi
  while IFS= read -r f; do
    out="$(git show ":$f" 2>/dev/null | grep -InEo "$DIGEST_RE" | LC_ALL=C awk -v f="$f" '
      {
      if (!match($0, /^[0-9]+:/)) next
      line = substr($0, 1, RLENGTH - 1)
      tok = substr($0, RLENGTH + 1)
      h = tok
      sub(/^sha256:/, "", h)
      if (length(h) != 64) { printf "%s:%s: %s\n", f, line, tok; bad = 1 }
      }
      END { exit bad }
    ')"
    if [[ -n "$out" ]]; then
      echo "$out"
      bad=1
    fi
  done <<< "$files"
  if ((bad)); then
    echo "  forbidden: sha256 digest without exactly 64 hex characters" >&2
    return 1
  fi
  return 0
}

# ---------------------------------------------------------------------------
# file_headers: every staged hand-written file starts with a comment that
# names the file's purpose, using the right comment character per type.
# Staged files must also be free of stub markers (the words TODO, FIXME or
# HACK followed by a colon).
# ---------------------------------------------------------------------------

check_file_headers() {
  local files f expect head ok bad=0 todos
  if git diff --cached --quiet; then
    echo "  nothing staged, check skipped"
    return 0
  fi
  files="$(staged_files)"
  if [[ -z "$files" ]]; then
    echo "  no staged files"
    return 0
  fi
  while IFS= read -r f; do
    case "$f" in
      *.cpp|*.hpp|*.h|*.qml|*.js)  expect="slash" ;;
      *.sh|*.bash)                 expect="hash-after-shebang" ;;
      *.yaml|*.yml|*.toml|*.ini|*.cmake|*.service|*.pa|*.desktop|*.conf|Dockerfile*|\
      CMakeLists.txt|*/CMakeLists.txt|.gitignore|.clang-format|.editorconfig|.qmllint.ini|\
      */00-packages) expect="hash" ;;
      *.md)                        expect="hash" ;;
      *)                           continue ;;  # unknown types are not guessed
    esac
    head="$(git show ":$f" 2>/dev/null | head -n 4)"
    ok=0
    case "$expect" in
      hash)
        # a leading "# syntax=" style directive line counts as a comment too
        head -n1 <<<"$head" | grep -q '^#' && ok=1 ;;
      hash-after-shebang)
        if head -n1 <<<"$head" | grep -q '^#!'; then
          tail -n +2 <<<"$head" | grep -q '^#' && ok=1
        else
          head -n1 <<<"$head" | grep -q '^#' && ok=1
        fi ;;
      slash) head -n1 <<<"$head" | grep -qE '^(//|/\*)' && ok=1 ;;
    esac
    if ((! ok)); then
      echo "  $f: file header missing (expected $expect comment in the first lines)"
      bad=1
    fi
    todos="$(git show ":$f" 2>/dev/null | grep -nE '\b(TODO|FIXME|HACK):' | head -n 3 || true)"
    if [[ -n "$todos" ]]; then
      printf '%s\n' "$todos" | awk -v f="$f" '{print f ":" $0}'
      bad=1
    fi
  done <<< "$files"
  if ((bad)); then
    {
      echo "  forbidden: file without header comment or with stub markers (TODO, FIXME, HACK followed by a colon)"
      echo "  third-party files and JSON are exempt (see check_file_headers in pre-commit.sh)"
    } >&2
    return 1
  fi
  return 0
}

# ---------------------------------------------------------------------------
# comment_semicolons: comment lines must not contain a semicolon
# ---------------------------------------------------------------------------

check_comment_semicolons() {
  local files f out bad=0
  if git diff --cached --quiet; then
    echo "  nothing staged, check skipped"
    return 0
  fi
  files="$(staged_files)"
  if [[ -z "$files" ]]; then
    echo "  no staged files"
    return 0
  fi
  while IFS= read -r f; do
    case "$f" in
      *.sh|*.bash|*.yml|*.yaml|*.toml|*.ini|*.cmake|*.service|*.pa|*.conf|Dockerfile*|\
      CMakeLists.txt|*/CMakeLists.txt|.gitignore|.clang-format|.editorconfig|*/00-packages)
        out="$(set -o pipefail; git show ":$f" 2>/dev/null | LC_ALL=C.UTF-8 grep -nP -I '^[[:space:]]*#(?!!).*(?<!&[A-Za-z0-9#]{1,10});' || true)" ;;
      *.cpp|*.hpp|*.h|*.qml|*.js)
        out="$(set -o pipefail; git show ":$f" 2>/dev/null | LC_ALL=C.UTF-8 grep -nP -I '^[[:space:]]*(//|\*|/\*).*(?<!&[A-Za-z0-9#]{1,10});' || true)" ;;
      *)
        continue ;;
    esac
    if [[ -n "$out" ]]; then
      printf '%s\n' "$out" | awk -v f="$f" '{print f ":" $0}'
      bad=1
    fi
  done <<< "$files"
  if ((bad)); then
    echo "  forbidden: semicolon in a comment line (hard rule, HTML entities like &amp; excepted)" >&2
    return 1
  fi
  return 0
}

# ---------------------------------------------------------------------------
# check registry
# ---------------------------------------------------------------------------

CHECKS=(
  check_gitleaks
  check_local_only
  check_no_remote_ips
  check_docker_digests
  check_file_headers
  check_typography
  check_comment_semicolons
)

# The pre-commit hook does not see the commit message, the commit-msg hook
# checks it in its own mode.
if [[ "$MODE" == "commit-msg" ]]; then
  CHECKS=(check_commit_msg)
fi

# ---------------------------------------------------------------------------
# runner
# ---------------------------------------------------------------------------

is_skipped() {
  case ",${SKIP:-}," in *",$1,"*) return 0 ;; esac
  return 1
}

if [[ "$MODE" == "commit-msg" ]]; then
  echo "commit-msg: checking commit message ($MSG_FILE)"
else
  echo "pre-commit: running checks in $REPO_ROOT"
fi
for check in "${CHECKS[@]}"; do
  name="${check#check_}"
  if is_skipped "$name"; then
    echo "==> $name: skipped (SKIP=${SKIP:-})"
    continue
  fi
  echo "==> $name"
  if "$check"; then
    echo "    ok"
  else
    echo "    FAILED"
    FAILED_CHECKS+=("$name")
  fi
done

if ((${#FAILED_CHECKS[@]} > 0)); then
  echo
  echo "$MODE: ${#FAILED_CHECKS[@]} check(s) failed: ${FAILED_CHECKS[*]}, commit aborted."
  exit 1
fi
echo "$MODE: all checks passed."
