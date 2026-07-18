#!/bin/bash
# Install Harper-ls, a language-aware prose linter (LSP server, plus a CLI mode).
#
# For the tool-install pattern, see the README.md in this directory.
#
# Project config lives in /.harper-ls.json; this image only ships the binary.
# To bump: change HARPER_VERSION, then refetch both arch assets and recompute
# their SHA-256 sums.

set -euo pipefail

# Pins — exported so fetch-verified resolves HARPER_SHA256_AMD64/_ARM64.
export HARPER_VERSION=2.0.0
export HARPER_SHA256_AMD64=9fb5d73d66e07db0efc76f124e7ea253512d2b947dbba4636f95c32e8c1c647b
export HARPER_SHA256_ARM64=8ed3d68ff1fbfa1244982393aff917c9b1126dcaee8ba5f8bc5957c56ebc5adb

# Architecture mapping: 'amd64' → 'x86_64'; 'arm64' → 'aarch64'.
fetch-verified HARPER x86_64 aarch64 /tmp/harper-ls.tar.gz \
    "https://github.com/Automattic/harper/releases/download/v${HARPER_VERSION}/harper-ls-@ARCH@-unknown-linux-gnu.tar.gz"
tar -xzf /tmp/harper-ls.tar.gz -C /tmp/ harper-ls
install -m 755 -o root -g root /tmp/harper-ls /usr/local/bin/
rm /tmp/harper-ls.tar.gz /tmp/harper-ls
