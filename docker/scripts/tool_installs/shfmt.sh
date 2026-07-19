#!/bin/bash
# Install shfmt, the shell formatter (mvdan/sh, single static binary release).
#
# For the tool-install pattern, see the README.md in this directory.
#
# Pairs with shellcheck: format first to remove style noise, then lint for real
# bugs (see dev_docs/editor_vscode.md for the foxundermoon.shell-format wiring).
# To bump: change SHFMT_VERSION, then refetch both arch assets and recompute
# their SHA-256 sums.

set -euo pipefail

# Pins — exported so fetch-verified resolves SHFMT_SHA256_AMD64/_ARM64.
export SHFMT_VERSION=3.13.1
export SHFMT_SHA256_AMD64=fb096c5d1ac6beabbdbaa2874d025badb03ee07929f0c9ff67563ce8c75398b1
export SHFMT_SHA256_ARM64=32d92acaa5cd8abb29fc49dac123dc412442d5713967819d8af2c29f1b3857c7

# Single static binary; no extraction. Arch names use TARGETARCH unchanged.
fetch-verified SHFMT amd64 arm64 /tmp/shfmt \
    "https://github.com/mvdan/sh/releases/download/v${SHFMT_VERSION}/shfmt_v${SHFMT_VERSION}_linux_@ARCH@"
install -m 755 -o root -g root /tmp/shfmt /usr/local/bin/shfmt
rm /tmp/shfmt
