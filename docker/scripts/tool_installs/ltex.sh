#!/bin/bash
# Install LTeX-ls-plus, the LanguageTool LSP server (community fork of ltex-ls).
#
# For the tool-install pattern, see the README.md in this directory.
#
# Tarball bundles its own JRE — no separate Java install needed. Project rules
# live in .ltex/ at the repo root. To bump: change LTEX_LS_PLUS_VERSION, then
# refetch both arch assets and recompute their SHA-256 sums.

set -euo pipefail

# Pins — exported so fetch-verified resolves LTEX_LS_PLUS_SHA256_AMD64/_ARM64.
export LTEX_LS_PLUS_VERSION=18.6.1
export LTEX_LS_PLUS_SHA256_AMD64=32ca6ac29fcfa58bf037cc4f1c8609fe72f690597a25faa1dbcf4909b73aec63
export LTEX_LS_PLUS_SHA256_ARM64=fe8f92e8b341fee667faa891e31bea38fee7237c1181e99ae09db24bf9a22766

# Architecture mapping: 'amd64' → 'x64'; 'arm64' → 'aarch64'.
# Extract into a dedicated /usr/local/share/ltex-ls-plus/ to avoid stomping on a
# shared parent: the upstream tarball has a top-level './' entry with restrictive
# perms (uid 1001, mode 0700) that tar would apply to whatever dir it extracts
# into. tar --no-same-owner installs root-owned; chmod a+rX,a-s reopens
# read+traverse (the 0700 entry would otherwise leave the tree unreadable to dev)
# and strips any setuid/setgid the archive carried. A symlink puts it on PATH.
fetch-verified LTEX_LS_PLUS x64 aarch64 /tmp/ltex.tar.gz \
    "https://github.com/ltex-plus/ltex-ls-plus/releases/download/${LTEX_LS_PLUS_VERSION}/ltex-ls-plus-${LTEX_LS_PLUS_VERSION}-linux-@ARCH@.tar.gz"
mkdir -p /usr/local/share/ltex-ls-plus
tar --no-same-owner -xzf /tmp/ltex.tar.gz -C /usr/local/share/ltex-ls-plus
chmod -R a+rX,a-s /usr/local/share/ltex-ls-plus
ln -s "/usr/local/share/ltex-ls-plus/ltex-ls-plus-${LTEX_LS_PLUS_VERSION}/bin/ltex-ls-plus" /usr/local/bin/ltex-ls-plus
rm /tmp/ltex.tar.gz
