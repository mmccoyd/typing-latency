#!/bin/bash
# Install the Tree-sitter parser CLI (parser development and debugging).
#
# For the tool-install pattern, see the README.md in this directory.
#
# To bump: change TREE_SITTER_VERSION, then refetch both arch assets and
# recompute their SHA-256 sums.

set -euo pipefail

# Pins — exported so fetch-verified resolves TREE_SITTER_SHA256_AMD64/_ARM64.
export TREE_SITTER_VERSION=0.26.8
export TREE_SITTER_SHA256_AMD64=9754a32800f0b970152782df177b4a47c711e34e651a7aceb384d8bd29fa136e
export TREE_SITTER_SHA256_ARM64=e339d6533b20830dd1666fe320aff85d301b3f59964a3836870b77f4827f9a17

# The release asset is a plain gzipped binary (not a tarball).
# Architecture mapping: 'amd64' → 'x64'; 'arm64' stays 'arm64'.
fetch-verified TREE_SITTER x64 arm64 /tmp/tree-sitter.gz \
    "https://github.com/tree-sitter/tree-sitter/releases/download/v${TREE_SITTER_VERSION}/tree-sitter-linux-@ARCH@.gz"
gunzip /tmp/tree-sitter.gz
install -m 755 -o root -g root /tmp/tree-sitter /usr/local/bin/tree-sitter
rm /tmp/tree-sitter
