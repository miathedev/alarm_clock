# syntax=docker/dockerfile:1
#
# Dev container for the alarm-clock app: Debian trixie + Qt6 dev packages,
# matching the CI compile gate and the Pi's Raspberry Pi OS (trixie).
#
#   code .  ->  "Reopen in Container"
#
# Inside the container everything is headless: QT_QPA_PLATFORM=offscreen is set
# via "containerEnv" in devcontainer.json, so every launch config works (the
# "desktop window" config included). Remote debugging against the Pi works via
# the host network ("runArgs": ["--network", "host"] - mDNS alarm-clock.local
# resolves, on Docker Desktop without host networking use the Pi's IP in
# alarmclock.piHost instead).

FROM debian:trixie

ENV DEBIAN_FRONTEND=noninteractive

COPY deploy/build-deps.txt /tmp/build-deps.txt
RUN apt-get update \
    && grep -v '^#' /tmp/build-deps.txt | xargs apt-get install -y --no-install-recommends \
    && apt-get install -y --no-install-recommends \
        gdb clangd clang-format clang-tidy \
        openssh-client rsync ca-certificates git curl sudo \
        libfontconfig1 libdbus-1-3 \
    && rm -rf /var/lib/apt/lists/*

RUN useradd -m -s /bin/bash vscode \
    && echo "vscode ALL=(ALL) NOPASSWD:ALL" >> /etc/sudoers

USER vscode
WORKDIR /workspace
