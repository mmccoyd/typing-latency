#!/bin/bash
# Install the pikchr diagram CLI from source.
#
# Pikchr is a diagram language by D. Richard Hipp (SQLite author).
# Source: drhsqlite/pikchr on GitHub (mirror of the Fossil repo at pikchr.org).
# pikchr.org uses Fossil VCS and is not on our firewall allowlist; GitHub is.
#
# The build downloads three C files and compiles twice with gcc.
# Total time: ~2-3 seconds on modern hardware.
#
# Usage:
#   bash install_pikchr.sh              # installs to /usr/local/bin
#   bash install_pikchr.sh ~/bin        # installs to custom directory
#
# Requirements: gcc (or cc), curl

set -euo pipefail

TAG="version-1.0.0"
BASE_URL="https://raw.githubusercontent.com/drhsqlite/pikchr/${TAG}"
INSTALL_DIR="${1:-/usr/local/bin}"

# Idempotent: skip if already installed
if command -v pikchr &>/dev/null; then
    echo "pikchr already installed: $(command -v pikchr)"
    exit 0
fi

BUILD_DIR="$(mktemp -d)"
trap 'rm -rf "$BUILD_DIR"' EXIT

echo "Building pikchr (${TAG})..."

# Download source files
curl -fsSL -o "${BUILD_DIR}/lemon.c"  "${BASE_URL}/lemon.c"
curl -fsSL -o "${BUILD_DIR}/lempar.c" "${BASE_URL}/lempar.c"
curl -fsSL -o "${BUILD_DIR}/pikchr.y" "${BASE_URL}/pikchr.y"

# Build lemon (parser generator), then generate and compile pikchr
cd "${BUILD_DIR}"
gcc -o lemon lemon.c
./lemon pikchr.y
gcc -DPIKCHR_SHELL -o pikchr pikchr.c -lm

# Install
mkdir -p "${INSTALL_DIR}"
install -m 755 pikchr "${INSTALL_DIR}/pikchr"
echo "Installed: ${INSTALL_DIR}/pikchr"
