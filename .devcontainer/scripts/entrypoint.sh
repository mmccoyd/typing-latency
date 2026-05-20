#!/bin/bash
# .devcontainer/scripts/entrypoint.sh
#
# Container entrypoint for the docker compose flow. Invoked from
# compose.yaml's `command:` on every container start.
#
# Responsibilities:
#   1. init-firewall.sh — every start. nftables rules are
#      per-container-instance, so reprogram every time. Failures
#      here are fatal (set -e propagates); init-firewall.sh's own
#      ERR trap leaves a deny-all ruleset before exiting, so
#      "firewall broken" never means "firewall absent".
#   2. post-create.sh — once per container instance, gated by a
#      sentinel at /home/dev/.post-create-done. The sentinel
#      lives in the image-writable layer (not any named volume)
#      so:
#        - `compose restart`         — sentinel kept, skipped.
#        - `compose down && up`      — fresh container, runs.
#        - image rebuild             — runs.
#      The sentinel is spoofable by anything running as `dev`,
#      but only gates workflow setup (githooks, Claude hooks,
#      vale sync, uv sync). The firewall above is the actual
#      security boundary and runs unconditionally.
#
# Failure handling for post-create:
#   Failures log to stderr and append to /run/container-degraded
#   (the zsh login banner reads it, so every `docker compose
#   exec dev zsh` surfaces the warning). The sentinel stays
#   absent so the next start retries. The container does not
#   crash — the dev can exec in and debug instead of facing a
#   container that won't `up`.

set -euo pipefail
IFS=$'\n\t'

SENTINEL=/home/dev/.post-create-done
DEGRADED=/run/container-degraded

# Firewall every start. Failure is fatal (set -e); init-firewall's
# ERR trap leaves a deny-all ruleset before propagating non-zero.
sudo /usr/local/bin/init-firewall.sh

# Post-create once per container instance. cd into /workspace so
# the script's relative paths (.devcontainer/scripts/..., docs/,
# uv invocations) resolve from the repo root as designed.
if [ ! -f "$SENTINEL" ]; then
    cd /workspace
    if .devcontainer/scripts/post-create.sh; then
        touch "$SENTINEL"
    else
        # Surface via stderr (docker compose logs) and the
        # degraded-banner channel that init-firewall.sh already
        # plumbs through to the zsh login banner.
        echo "ERROR: post-create.sh failed (will retry on next compose down/up)" >&2
        echo "post-create ERROR: setup script failed; sentinel not written" \
            >> "$DEGRADED"
        chmod 644 "$DEGRADED" 2> /dev/null || true
    fi
fi

# Stay alive so `docker compose exec` can attach.
exec sleep infinity
