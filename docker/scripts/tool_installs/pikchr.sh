#!/bin/bash
# Build and install the pikchr diagram CLI from source.
#
# The source-build exception in this directory (the others fetch a verified
# release binary); see the README.md here for the shared conventions.
#
# Pikchr is a diagram language by D. Richard Hipp (SQLite author).
# Source: drhsqlite/pikchr on GitHub (mirror of the Fossil repo at pikchr.org).
# pikchr.org uses Fossil VCS and is not on our firewall allowlist; GitHub is.
#
# The build downloads three C files and compiles twice with gcc.
# Total time: ~2-3 seconds on modern hardware.
#
# Threat model and pinning:
# - The build COMPILES and EXECUTES `lemon` from raw GitHub source. A tampered
#   `lemon.c` would run with the privileges of whoever invoked the script.
# - Run as a non-root user when possible; the Dockerfile invokes this as `dev`
#   and a separate root step copies the built binary to /usr/local/bin.
# - Source is pinned by COMMIT SHA, not tag — tags can be force-moved.
# - Each downloaded file is verified against an embedded SHA-256 sum.
#   To bump the version: change COMMIT, refetch, recompute sums.
#
# Usage:
#   bash pikchr.sh                    # installs to /usr/local/bin
#   bash pikchr.sh /tmp/pikchr-build  # installs to a custom directory
#
# Requirements: gcc (or cc), curl, sha256sum

set -euo pipefail

# Pinned drhsqlite/pikchr commit. PIKCHR_VERSION is the human-readable label
# (build-log clarity); the COMMIT SHA + SHA256SUMS below are the real integrity
# pins. The label defaults to the pinned tag but honors an environment override.
COMMIT="f3ca802e77c283adbcae0584b92d539ff7184237"
BASE_URL="https://raw.githubusercontent.com/drhsqlite/pikchr/${COMMIT}"
INSTALL_DIR="${1:-/usr/local/bin}"
PIKCHR_VERSION="${PIKCHR_VERSION:-1.0.0}"

# Idempotent: skip if pikchr is already on PATH (reruns outside Docker)
if command -v pikchr &> /dev/null; then
    echo "pikchr already installed: $(command -v pikchr)"
    exit 0
fi

BUILD_DIR="$(mktemp -d)"
trap 'rm -rf "$BUILD_DIR"' EXIT

echo "Building pikchr v${PIKCHR_VERSION} (commit ${COMMIT:0:12})..."

# Fetch the three source files at the pinned commit
curl -fsSL -o "${BUILD_DIR}/lemon.c" "${BASE_URL}/lemon.c"
curl -fsSL -o "${BUILD_DIR}/lempar.c" "${BASE_URL}/lempar.c"
curl -fsSL -o "${BUILD_DIR}/pikchr.y" "${BASE_URL}/pikchr.y"

# Verify integrity against pinned hashes — fails the build on mismatch,
# protecting against a force-moved tag, registry compromise, or MITM.
cat > "${BUILD_DIR}/SHA256SUMS" << 'EOF'
3222fcab2fe125e7854f9665af58af4c7a0da20394cd058b90f7cf26708d0fe2  lemon.c
d4f6ee3b4d439e42318ac9563d712c503cb68c0cb302e51616656ae53e80723b  lempar.c
4b72e2a69d136af87cad4d93159b1e5dcf9c8b195818a871db1f8a3dbb762256  pikchr.y
EOF
(cd "${BUILD_DIR}" && sha256sum -c SHA256SUMS)

# Build lemon (parser generator), then generate and compile pikchr
cd "${BUILD_DIR}"
gcc -o lemon lemon.c
./lemon pikchr.y
gcc -DPIKCHR_SHELL -o pikchr pikchr.c -lm

# Install — works without sudo when INSTALL_DIR is user-writable
mkdir -p "${INSTALL_DIR}"
install -m 755 pikchr "${INSTALL_DIR}/pikchr"
echo "Installed: ${INSTALL_DIR}/pikchr"
