#!/bin/bash
# Install lazygit, the terminal Git UI.
#
# For the tool-install pattern, see the README.md in this directory.
#
# Manual install (not apt) for a recent version and to avoid pulling in apt's
# git. Pins come from lazygit's published checksums.txt. To bump: change
# LAZYGIT_VERSION, then copy the new AMD64 and ARM64 sums from that file.

set -euo pipefail

# Pins — exported so fetch-verified resolves LAZYGIT_SHA256_AMD64/_ARM64.
export LAZYGIT_VERSION=0.61.1
export LAZYGIT_SHA256_AMD64=1b91e660700f2332696726b635202576b543e2bc49b639830dccd26bc5160d5d
export LAZYGIT_SHA256_ARM64=20b1abb2bee5dfd46173b9047353eb678bc51a23839e821958d0b1863ab1655e

# Architecture mapping: 'amd64' → 'x86_64'; 'arm64' stays 'arm64'.
fetch-verified LAZYGIT x86_64 arm64 /tmp/lazygit.tar.gz \
    "https://github.com/jesseduffield/lazygit/releases/download/v${LAZYGIT_VERSION}/lazygit_${LAZYGIT_VERSION}_linux_@ARCH@.tar.gz"
tar -xzf /tmp/lazygit.tar.gz -C /tmp lazygit
install -m 755 -o root -g root /tmp/lazygit /usr/local/bin/
rm /tmp/lazygit.tar.gz /tmp/lazygit
