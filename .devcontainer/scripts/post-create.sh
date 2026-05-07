#!/bin/bash
# Run the devcontainer's postCreate steps once after the workspace mounts.
# Invoked by devcontainer.json postCreateCommand; runs as user dev.
set -euo pipefail

# Wire the repo's .githooks/ directory as git's active hooks path.
git config core.hooksPath .githooks

# Deploy the Claude Code PreToolUse hooks into ~/.claude/.
.devcontainer/scripts/install-claude-hooks.sh

# Pull the Vale style packages configured in docs/.vale.ini.
(cd docs && vale sync)
