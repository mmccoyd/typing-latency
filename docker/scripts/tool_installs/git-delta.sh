#!/bin/bash
# Install git-delta, for nicer diffs in the terminal.
#
# For the tool-install pattern, see the README.md in this directory.
#
# Shipped as a .deb and installed with dpkg (unlike the other tools, which are
# plain binaries). To bump: change GIT_DELTA_VERSION, then refetch both arch
# assets and recompute their SHA-256 sums.

set -euo pipefail

# Pins — exported so fetch-verified resolves GIT_DELTA_SHA256_AMD64/_ARM64.
export GIT_DELTA_VERSION=0.18.2
export GIT_DELTA_SHA256_AMD64=1658c7b61825d411b50734f34016101309e4b6e7f5799944cf8e4ac542cebd7f
export GIT_DELTA_SHA256_ARM64=937781aa7788e1510858743fff6c9a8b4a69fe0a22a7c8a69493e633227939a9

# Asset names use TARGETARCH unchanged ('amd64', 'arm64').
fetch-verified GIT_DELTA amd64 arm64 /tmp/git-delta.deb \
    "https://github.com/dandavison/delta/releases/download/${GIT_DELTA_VERSION}/git-delta_${GIT_DELTA_VERSION}_@ARCH@.deb"
dpkg -i /tmp/git-delta.deb
rm /tmp/git-delta.deb
