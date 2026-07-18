#!/bin/bash
# Install Neovim, the in-container editor, from its prebuilt release tarball.
#
# For the tool-install pattern, see the README.md in this directory.
#
# To bump: change NVIM_VERSION, then refetch both arch assets and recompute
# their SHA-256 sums.

set -euo pipefail

# Pins — exported so fetch-verified resolves NVIM_SHA256_AMD64/_ARM64.
export NVIM_VERSION=0.12.3
export NVIM_SHA256_AMD64=c441b547142860bf01bcce39e36cbed185c41112813e15443b16e5237750724d
export NVIM_SHA256_ARM64=e055af73fa9c72b37456da8d204fa5c09850bc07e80e9176fe3b87d4afb7a3fc

# Prebuilt release binary, extracted to /opt and symlinked onto PATH.
# Architecture mapping: 'amd64' → 'x86_64'; 'arm64' stays 'arm64'.
# The extracted dir embeds the arch slug; the rm -rf before extraction leaves
# exactly one nvim-linux-* dir, so the symlink glob resolves unambiguously.
# tar --no-same-owner installs root-owned; chmod a+rX,a-s lets dev read and run
# the tree and strips any setuid/setgid the archive carried.
fetch-verified NVIM x86_64 arm64 /tmp/nvim.tar.gz \
    "https://github.com/neovim/neovim/releases/download/v${NVIM_VERSION}/nvim-linux-@ARCH@.tar.gz"
rm -rf /opt/nvim-linux-*
tar --no-same-owner -C /opt -xzf /tmp/nvim.tar.gz
chmod -R a+rX,a-s /opt/nvim-linux-*
ln -sf /opt/nvim-linux-*/bin/nvim /usr/local/bin/nvim
rm /tmp/nvim.tar.gz
