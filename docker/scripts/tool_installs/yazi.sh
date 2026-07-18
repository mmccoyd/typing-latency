#!/bin/bash
# Install Yazi, the terminal file manager (previews result graphs via sixel/kitty).
#
# For the tool-install pattern, see the README.md in this directory.
#
# The zip carries just the yazi + ya binaries (glibc-only); its preview helpers
# are runtime shell-outs, so this installs selectively. The .deb is avoided: it
# hard-depends several heavy helpers we don't need. To bump: change YAZI_VERSION,
# then refetch both arch assets and recompute their SHA-256 sums.

set -euo pipefail

# Pins — exported so fetch-verified resolves YAZI_SHA256_AMD64/_ARM64.
export YAZI_VERSION=26.5.6
export YAZI_SHA256_AMD64=1c9096f0a83b8102c194385f644cdeff93cc8269426163c9d033041ebd537bd2
export YAZI_SHA256_ARM64=c38b07961e7fc4c76503fd0f4a1b4bd0b379a99835b818cd899b0315c728e1e1

# Architecture mapping: 'amd64' → 'x86_64'; 'arm64' → 'aarch64'.
fetch-verified YAZI x86_64 aarch64 /tmp/yazi.zip \
    "https://github.com/sxyazi/yazi/releases/download/v${YAZI_VERSION}/yazi-@ARCH@-unknown-linux-gnu.zip"
unzip -q /tmp/yazi.zip -d /tmp/yazi
install -m 755 -o root -g root /tmp/yazi/*/yazi /tmp/yazi/*/ya /usr/local/bin/
rm -rf /tmp/yazi.zip /tmp/yazi
