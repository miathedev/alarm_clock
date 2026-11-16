#!/usr/bin/env bash
#
# pi-conf.sh - single source of truth for the Pi target.
#
# Prints KEY=VALUE lines to be eval'd by the other scripts:
#     eval "$(scripts/pi-conf.sh)"
#
# Values are read from the "alarmclock.*" keys in .vscode/settings.json
# (edit them there - the same values are used by .vscode/launch.json via
# ${config:...} substitution, so there is exactly one place to change).

set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SETTINGS="$REPO_ROOT/.vscode/settings.json"

if [ ! -f "$SETTINGS" ]; then
    echo "ERROR: $SETTINGS not found" >&2
    exit 1
fi

# settings.json is JSONC (comments, trailing commas), so strip those and parse it as JSON.
# Prints the validated values as KEY=VALUE lines (see the heredoc below).
CONF="$(python3 -I - "$SETTINGS" <<'PY'
import json, re, sys

text = open(sys.argv[1], encoding="utf-8").read()
# Drop // comments that are not inside a string, then trailing commas.
text = re.sub(r'("(?:\\.|[^"\\])*")|//[^\n]*', lambda m: m.group(1) or "", text)
text = re.sub(r",(\s*[}\]])", r"\1", text)
cfg = json.loads(text)
keys = [("PI_HOST", "piHost"), ("PI_USER", "piUser"), ("PI_SSH_PORT", "piSshPort"),
        ("PI_APP_DIR", "piAppDir"), ("GDBSERVER_PORT", "gdbserverPort"),
        ("QML_DEBUG_PORT", "qmlDebugPort")]
for var, key in keys:
    value = cfg.get("alarmclock." + key)
    if value in (None, ""):
        sys.exit("ERROR: alarmclock.%s missing or empty in %s" % (key, sys.argv[1]))
    print('%s="%s"' % (var, value))
PY
)"

cat <<EOF
REPO_ROOT="$REPO_ROOT"
$CONF
EOF
