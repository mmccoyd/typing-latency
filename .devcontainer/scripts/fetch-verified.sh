#!/bin/bash
# Fetch a release asset over HTTPS and verify it against a pinned SHA-256.
#
# Centralizes the arch-select + checksum-verify boilerplate that the
# GitHub-release tool installs in the Dockerfile would otherwise repeat.
# The trust boundary is HTTPS to github.com — already unconditional for
# this image — so the SHA-256 pin is what turns a force-moved tag, a
# tampered asset, or a registry/MITM swap into a build failure instead of
# a silent substitution.
#
# Arch handling: Docker's TARGETARCH ('amd64' or 'arm64') selects both the
# tool-specific arch slug (the release names differ: 'x86_64', 'x64',
# '64-bit', ...) and the matching pin. The two pins are read from the
# environment by name, derived from <prefix>:
#   <prefix>_SHA256_AMD64   <prefix>_SHA256_ARM64
# These are declared as ARGs in the Dockerfile, so they reach this script
# as environment variables during the build (same mechanism apt uses to
# read an ARG DEBIAN_FRONTEND). A missing pin aborts loudly rather than
# verifying against an empty hash.
#
# Usage:
#   fetch-verified <prefix> <amd64-slug> <arm64-slug> <dest> <url>
# where <url> contains the literal token @ARCH@ in place of the arch slug:
#   fetch-verified LAZYGIT x86_64 arm64 /tmp/lazygit.tar.gz \
#     "https://.../lazygit_${LAZYGIT_VERSION}_linux_@ARCH@.tar.gz"
#
# Requirements: bash (indirect expansion), wget, sha256sum.

set -euo pipefail

prefix="$1"
amd64_slug="$2"
arm64_slug="$3"
dest="$4"
url="$5"

# Map TARGETARCH onto this tool's arch slug and the name of its pin var.
case "${TARGETARCH:?TARGETARCH not set in build environment}" in
    amd64)
        arch="$amd64_slug"
        sha_var="${prefix}_SHA256_AMD64"
        ;;
    arm64)
        arch="$arm64_slug"
        sha_var="${prefix}_SHA256_ARM64"
        ;;
    *)
        echo "fetch-verified: unsupported TARGETARCH '$TARGETARCH'" >&2
        exit 1
        ;;
esac

# Indirect expansion resolves e.g. LAZYGIT_SHA256_AMD64; :? aborts the
# build with a clear message if the ARG wasn't declared or didn't reach us.
sha="${!sha_var:?$sha_var not set in build environment}"

# Substitute the arch slug into the URL, download, then fail on any mismatch.
# -nv (no-verbose) drops the progress bar but keeps the HTTP error line, so a
# force-moved or deleted tag fails with a visible reason, not just the URL above.
url="${url//@ARCH@/$arch}"
echo "fetch-verified: $url ($TARGETARCH)"
wget -nv -O "$dest" "$url"
echo "${sha}  ${dest}" | sha256sum -c
