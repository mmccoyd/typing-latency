#!/bin/bash
set -euo pipefail

# Fix ownership of /workspace-notes so user dev can write to it.
# Docker creates named volume mount points as root; this runs via
# sudo in postCreateCommand to hand ownership to dev.

if [ -d /workspace-notes ]; then
    chown dev:dev /workspace-notes
fi
