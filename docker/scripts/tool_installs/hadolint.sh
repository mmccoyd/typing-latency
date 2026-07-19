#!/bin/bash
# Install hadolint, the Dockerfile linter (single static binary release).
#
# For the tool-install pattern, see the README.md in this directory.
#
# hadolint also publishes a per-asset .sha256, but pinning here is stronger: a
# tampered binary fails the build even if its .sha256 moves with it. To bump:
# change HADOLINT_VERSION, then refetch both assets and recompute their sums.
# Project rules live at /workspace/.hadolint.yaml (suppressions documented there).

set -euo pipefail

# Pins — exported so fetch-verified resolves HADOLINT_SHA256_AMD64/_ARM64.
export HADOLINT_VERSION=2.14.0
export HADOLINT_SHA256_AMD64=6bf226944684f56c84dd014e8b979d27425c0148f61b3bd99bcc6f39e9dc5a47
export HADOLINT_SHA256_ARM64=331f1d3511b84a4f1e3d18d52fec284723e4019552f4f47b19322a53ce9a40ed

# Single static binary; no extraction.
# Architecture mapping: 'amd64' → 'x86_64'; 'arm64' stays 'arm64'.
fetch-verified HADOLINT x86_64 arm64 /tmp/hadolint \
    "https://github.com/hadolint/hadolint/releases/download/v${HADOLINT_VERSION}/hadolint-linux-@ARCH@"
install -m 755 -o root -g root /tmp/hadolint /usr/local/bin/hadolint
rm /tmp/hadolint
