#!/bin/bash
# Build pikchr from source using the drhsqlite/pikchr GitHub mirror.
#
# Pikchr is a diagram language by D. Richard Hipp (SQLite author).
# The canonical repo uses Fossil VCS at pikchr.org, but pikchr.org
# is not on our firewall allowlist. GitHub (drhsqlite/pikchr) is.
#
# The repo does not ship a pre-built pikchr.c — it's generated from
# pikchr.y (a Lemon parser grammar). So the build is:
#   1. Download lemon.c, lempar.c, pikchr.y from the GitHub mirror
#   2. Compile lemon (the parser generator)
#   3. Run lemon on pikchr.y to produce pikchr.c
#   4. Compile pikchr.c with -DPIKCHR_SHELL for the CLI tool
#
# Requirements: gcc (or clang), curl
# Tested with: tag version-1.0.0 on drhsqlite/pikchr
#
# TODO: Add this to the devcontainer build (Dockerfile or
#       postCreateCommand) so pikchr is available without manual setup.
#       Install to /usr/local/bin/pikchr.

set -euo pipefail

TAG="version-1.0.0"
BASE_URL="https://raw.githubusercontent.com/drhsqlite/pikchr/${TAG}"
BUILD_DIR="$(mktemp -d)"
INSTALL_DIR="${1:-/usr/local/bin}"

echo "Building pikchr (${TAG}) in ${BUILD_DIR}..."

# Step 1: Download source files
curl -fsSL -o "${BUILD_DIR}/lemon.c"    "${BASE_URL}/lemon.c"
curl -fsSL -o "${BUILD_DIR}/lempar.c"   "${BASE_URL}/lempar.c"
curl -fsSL -o "${BUILD_DIR}/pikchr.y"   "${BASE_URL}/pikchr.y"

# Step 2: Build lemon (parser generator)
gcc -o "${BUILD_DIR}/lemon" "${BUILD_DIR}/lemon.c"

# Step 3: Generate pikchr.c from pikchr.y
# Lemon looks for lempar.c (the template) in the current directory
cd "${BUILD_DIR}"
./lemon pikchr.y

# Step 4: Compile pikchr CLI
gcc -DPIKCHR_SHELL -o "${BUILD_DIR}/pikchr" "${BUILD_DIR}/pikchr.c" -lm

# Step 5: Install
echo "Installing to ${INSTALL_DIR}/pikchr"
cp "${BUILD_DIR}/pikchr" "${INSTALL_DIR}/pikchr"
chmod +x "${INSTALL_DIR}/pikchr"

# Cleanup
rm -rf "${BUILD_DIR}"

echo "Done. Test with: pikchr --svg-only somefile.pikchr"
