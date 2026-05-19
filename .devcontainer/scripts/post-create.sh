#!/bin/bash
# Run the container's post-create setup once after the workspace mounts.
# Invoked by scripts/entrypoint.sh (from compose.yaml's `command:`)
# on first start of each container instance; runs as user dev.
set -euo pipefail

# Wire the repo's .githooks/ directory as git's active hooks path.
git config core.hooksPath .githooks

# Deploy the Claude Code PreToolUse hooks into ~/.claude/.
.devcontainer/scripts/install-claude-hooks.sh

# Pull the Vale style packages configured in docs/.vale.ini.
(cd docs && vale sync)

# Build /workspace/.venv from uv.lock so the Ruff and Python extensions
# find the project interpreter on first activation rather than racing
# against a missing or stale venv (the bind-mounted .venv often points
# at a Python from a previous container's filesystem). --frozen reuses
# the lock as-is and surfaces a pyproject/lock mismatch instead of
# silently re-resolving against PyPI; the Dockerfile's warmup step has
# already populated ~/.cache/uv/, so this runs entirely from cache.
uv sync --frozen --group dev --group docs
