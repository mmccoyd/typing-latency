#!/bin/bash
# Install git-delta, for nicer diffs in the terminal.
#
# For the tool-install pattern, see the README.md in this directory.
#
# Installed from the release tarball, not the published .deb: dpkg would run the
# package's maintainer scripts as root, and all this needs is the single `delta`
# binary. To bump: change GIT_DELTA_VERSION, then refetch both arch assets and
# recompute their SHA-256 sums.

set -euo pipefail

# Pins — exported so fetch-verified resolves GIT_DELTA_SHA256_AMD64/_ARM64.
export GIT_DELTA_VERSION=0.18.2
export GIT_DELTA_SHA256_AMD64=99607c43238e11a77fe90a914d8c2d64961aff84b60b8186c1b5691b39955b0f
export GIT_DELTA_SHA256_ARM64=adf7674086daa4582f598f74ce9caa6b70c1ba8f4a57d2911499b37826b014f9

# Architecture mapping: 'amd64' → 'x86_64'; 'arm64' → 'aarch64'.
fetch-verified GIT_DELTA x86_64 aarch64 /tmp/git-delta.tar.gz \
    "https://github.com/dandavison/delta/releases/download/${GIT_DELTA_VERSION}/delta-${GIT_DELTA_VERSION}-@ARCH@-unknown-linux-gnu.tar.gz"
# Tarball wraps the binary in a versioned dir; extract all, install just delta.
mkdir -p /tmp/git-delta
tar -xzf /tmp/git-delta.tar.gz -C /tmp/git-delta
install -m 755 -o root -g root /tmp/git-delta/*/delta /usr/local/bin/
rm -rf /tmp/git-delta.tar.gz /tmp/git-delta
