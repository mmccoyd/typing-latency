#!/bin/bash
# Install Vale, the prose linter for documentation (spell, grammar, style).
#
# For the tool-install pattern, see the README.md in this directory.
#
# Pins come from Vale's published <version>_checksums.txt. To bump: change
# VALE_VERSION, then copy the new AMD64 and ARM64 sums from that file.

set -euo pipefail

# Pins — exported so fetch-verified resolves VALE_SHA256_AMD64/_ARM64.
export VALE_VERSION=3.14.1
export VALE_SHA256_AMD64=ff2b49ffaa9dcd246fd5008f03ff67746d2790b75bf4d3657e2fb9530fb96db3
export VALE_SHA256_ARM64=6a442a4ff1e67ff0beb08b608b039a38ab1f5bd6170afef903130a63831d1b2b

# Download + verify, extract just the vale binary, install it root-owned.
# Architecture mapping: 'amd64' → Vale '64-bit'; 'arm64' stays 'arm64'.
fetch-verified VALE 64-bit arm64 /tmp/vale.tar.gz \
    "https://github.com/errata-ai/vale/releases/download/v${VALE_VERSION}/vale_${VALE_VERSION}_Linux_@ARCH@.tar.gz"
tar -xzf /tmp/vale.tar.gz -C /tmp/ vale
install -m 755 -o root -g root /tmp/vale /usr/local/bin/
rm /tmp/vale.tar.gz /tmp/vale
