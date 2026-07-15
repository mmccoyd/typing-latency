# syntax=docker/dockerfile:1
FROM debian:trixie-slim

# Default shell for RUN: bash with -o pipefail so a piped step that
# fails (curl | bash, gpg --dearmor, etc.) fails the build instead of
# being masked by the final command's success. /bin/bash is in
# trixie-slim's base layer; this only changes RUN's shell, not /bin/sh.
SHELL ["/bin/bash", "-o", "pipefail", "-c"]

# Time zone
ARG TZ
ENV TZ="$TZ"

# apt-using RUNs clean up with apt; tarball RUNs don't.

# Versions: Pinned tool dependencies — update here when bumping

# Git: version control system
# pinned by commit SHA + tarball SHA-256 (URL is content-addressed at GitHub)
# so the build is immune to force-moved tags. GIT_VERSION is the tag's human
# label, used only to seed the `version` file GIT-VERSION-GEN reads. To bump:
# resolve the new tag's commit, refetch tarball, recompute SHA-256.
ARG GIT_VERSION=2.53.0
ARG GIT_COMMIT=67ad42147a7acc2af6074753ebd03d904476118f
ARG GIT_TARBALL_SHA256=89b73762be55037144c92eaf5d0657b644330770f66c584c1ba2e7b90b6218cf

# Per-arch download pins: each GitHub-release tool below carries a
# <TOOL>_SHA256_AMD64/_ARM64 pair that scripts/fetch-verified.sh checks at
# download time, so a force-moved tag or tampered asset fails the build.
# To bump a tool: change its _VERSION, then refetch both arch assets and
# recompute (sha256sum, or read a published checksums file where one exists).

# Git-delta: nicer terminal diffs
ARG GIT_DELTA_VERSION=0.18.2
ARG GIT_DELTA_SHA256_AMD64=1658c7b61825d411b50734f34016101309e4b6e7f5799944cf8e4ac542cebd7f
ARG GIT_DELTA_SHA256_ARM64=937781aa7788e1510858743fff6c9a8b4a69fe0a22a7c8a69493e633227939a9

# Lazygit: terminal git UI
ARG LAZYGIT_VERSION=0.61.1
ARG LAZYGIT_SHA256_AMD64=1b91e660700f2332696726b635202576b543e2bc49b639830dccd26bc5160d5d
ARG LAZYGIT_SHA256_ARM64=20b1abb2bee5dfd46173b9047353eb678bc51a23839e821958d0b1863ab1655e

# LLVM/clang: compiler
# Pinned to 22 for host clangd parity (installed from apt.llvm.org)
ARG LLVM_VERSION=22

# Pikchr: diagram renderer
# Pinned by COMMIT SHA + per-source-file SHA256 in install-pikchr.sh;
# This ARG is the human-readable label passed to the script for build-log clarity.
# Bump in lockstep with the COMMIT update.
ARG PIKCHR_VERSION=1.0.0

# Vale: prose linter
ARG VALE_VERSION=3.14.1
ARG VALE_SHA256_AMD64=ff2b49ffaa9dcd246fd5008f03ff67746d2790b75bf4d3657e2fb9530fb96db3
ARG VALE_SHA256_ARM64=6a442a4ff1e67ff0beb08b608b039a38ab1f5bd6170afef903130a63831d1b2b

# Harper-ls: grammar linter
ARG HARPER_VERSION=2.0.0
ARG HARPER_SHA256_AMD64=9fb5d73d66e07db0efc76f124e7ea253512d2b947dbba4636f95c32e8c1c647b
ARG HARPER_SHA256_ARM64=8ed3d68ff1fbfa1244982393aff917c9b1126dcaee8ba5f8bc5957c56ebc5adb

# Ltex-ls-plus: grammar and spell-check LSP
ARG LTEX_LS_PLUS_VERSION=18.6.1
ARG LTEX_LS_PLUS_SHA256_AMD64=32ca6ac29fcfa58bf037cc4f1c8609fe72f690597a25faa1dbcf4909b73aec63
ARG LTEX_LS_PLUS_SHA256_ARM64=fe8f92e8b341fee667faa891e31bea38fee7237c1181e99ae09db24bf9a22766

# Googletest: C++ unit-test framework
ARG GOOGLETEST_VERSION=1.17.0

# uv: Python package and venv manager
ARG UV_VERSION=0.11.16

# Tree-sitter: parser CLI
ARG TREE_SITTER_VERSION=0.26.8
ARG TREE_SITTER_SHA256_AMD64=9754a32800f0b970152782df177b4a47c711e34e651a7aceb384d8bd29fa136e
ARG TREE_SITTER_SHA256_ARM64=e339d6533b20830dd1666fe320aff85d301b3f59964a3836870b77f4827f9a17

# Neovim: in-container editor
ARG NVIM_VERSION=0.12.3
ARG NVIM_SHA256_AMD64=c441b547142860bf01bcce39e36cbed185c41112813e15443b16e5237750724d
ARG NVIM_SHA256_ARM64=e055af73fa9c72b37456da8d204fa5c09850bc07e80e9176fe3b87d4afb7a3fc

# Shfmt: shell formatter
ARG SHFMT_VERSION=3.13.1
ARG SHFMT_SHA256_AMD64=fb096c5d1ac6beabbdbaa2874d025badb03ee07929f0c9ff67563ce8c75398b1
ARG SHFMT_SHA256_ARM64=32d92acaa5cd8abb29fc49dac123dc412442d5713967819d8af2c29f1b3857c7

# Hadolint: Dockerfile linter
# Also publishes its own per-asset .sha256, but pinning here is stronger:
# a tampered binary fails the build even if its .sha256 moves with it.
ARG HADOLINT_VERSION=2.14.0
ARG HADOLINT_SHA256_AMD64=6bf226944684f56c84dd014e8b979d27425c0148f61b3bd99bcc6f39e9dc5a47
ARG HADOLINT_SHA256_ARM64=331f1d3511b84a4f1e3d18d52fec284723e4019552f4f47b19322a53ce9a40ed

# Yazi: terminal file manager
ARG YAZI_VERSION=26.5.6
ARG YAZI_SHA256_AMD64=1c9096f0a83b8102c194385f644cdeff93cc8269426163c9d033041ebd537bd2
ARG YAZI_SHA256_ARM64=c38b07961e7fc4c76503fd0f4a1b4bd0b379a99835b818cd899b0315c728e1e1

# Architecture: BuildKit auto-populates TARGETARCH (amd64, arm64, etc.)
# — same values as dpkg --print-architecture. Available in any RUN as $TARGETARCH.
ARG TARGETARCH

# Dev user: Create (uid/gid 1000)
RUN groupadd --gid 1000 dev && \
  useradd --uid 1000 --gid 1000 --shell /bin/zsh --create-home dev

# Pre-create companion mount points owned by dev. A fresh named volume
# inherits dev:dev ownership on first mount because Docker copies the
# image directory's contents and metadata into an empty volume. This
# removes the need for a runtime root chown on the released-default
# config. Bind-mount setups still rely on the host directory's uid
# matching dev (uid 1000) — see docs/companion_mounts_perms.md for the
# rare mismatch case and a manual fallback recipe.
RUN mkdir -p /workspace-notes /workspace-util && \
  chown dev:dev /workspace-notes /workspace-util

# OS packages
# All packages in a single layer — one update, grouped installs, one cleanup
RUN <<EOF
set -e
# Slim images strip /usr/share/doc/* — preserve fzf shell integration before apt runs
echo 'path-include /usr/share/doc/fzf/examples/*' > /etc/dpkg/dpkg.cfg.d/fzf-keep-examples
apt-get update

# Shell and basic tools
apt-get install -y --no-install-recommends \
  curl wget ca-certificates less git-absorb procps sudo tzdata locales \
  zsh fzf man-db unzip gnupg2 jq \
  nano vim ripgrep fd-find

# Yazi preview and navigation helpers, not already above:
# -   file (MIME detection that routes previews)
# -   zoxide (directory jumping)
# -   7zip (archive browsing).
# The heavier helpers are skipped:
# ffmpeg, imagemagick, poppler-utils, and the X/Wayland clipboard tools.
apt-get install -y --no-install-recommends \
  file zoxide 7zip

# Shell linting — shellcheck is a static analyzer for sh/bash scripts.
# Picked up automatically by the VS Code timonwong.shellcheck extension and
# by Neovim's bash-language-server, both of which find it on PATH. See
# dev_docs/editor_vscode.md and dev_docs/editor_nvim_*.md.
apt-get install -y --no-install-recommends \
  shellcheck

# Networking and firewall
apt-get install -y --no-install-recommends \
  nftables iproute2 dnsutils aggregate

# C++ development — project-specific (firmware); omit for non-C++ containers.
# clang/clang-format/clang-tidy/clangd are NOT installed here — they come from
# apt.llvm.org at v22 below, for parity with host (see notes/linux_host_setup).
apt-get install -y --no-install-recommends \
  build-essential cmake ninja-build \
  gdb lldb bear ccache valgrind

# Python development
apt-get install -y --no-install-recommends \
  python3 python3-pip python3-venv python3-dev

# Git source-build deps — feed the version-2.53 build later in the
# Dockerfile. Apt's git (above) handles every build-time `git` invocation;
# the source build is for runtime host-container .git/ sync only. Kept
# resident in the image (not purged) — they're general C dev headers and
# fit a C/C++ container's posture.
apt-get install -y --no-install-recommends \
  libcurl4-openssl-dev libssl-dev zlib1g-dev libexpat1-dev

# Cleanup
apt-get clean
rm -rf /var/lib/apt/lists/*

# Link: fd -> fdfind. Debian packages as fdfind to avoid name conflict
ln -s "$(which fdfind)" /usr/local/bin/fd

# Localization: So bash doesn't warn on every invocation
sed -i 's/# en_US.UTF-8 UTF-8/en_US.UTF-8 UTF-8/' /etc/locale.gen
locale-gen
EOF

# Download helper: `fetch-verified <prefix> <amd64-slug> <arm64-slug> <dest> <url>`
# fetches a release asset and verifies it against the per-arch SHA-256 pins
# in the ARG block (read from the build env as <prefix>_SHA256_AMD64/_ARM64).
# Kept on PATH so every GitHub-release install below shares one verify path.
COPY --chmod=755 docker/scripts/fetch-verified.sh /usr/local/bin/fetch-verified

# Lazygit: Terminal Git UI.
# Manual install for a recent version and to avoid pulling in apt-get git.
# SHA-256 verified by fetch-verified against LAZYGIT_SHA256_* — the pins are
# read from lazygit's published checksums.txt.
# Architecture mapping: 'amd64' → 'x86_64'; 'arm64' stays 'arm64'.
RUN fetch-verified LAZYGIT x86_64 arm64 /tmp/lazygit.tar.gz \
        "https://github.com/jesseduffield/lazygit/releases/download/v${LAZYGIT_VERSION}/lazygit_${LAZYGIT_VERSION}_linux_@ARCH@.tar.gz" && \
    tar -xzf /tmp/lazygit.tar.gz -C /tmp lazygit && \
    install -m 755 -o root -g root /tmp/lazygit /usr/local/bin/ && \
    rm /tmp/lazygit.tar.gz /tmp/lazygit

# LLVM: Add apt.llvm.org repo and install the pinned clang toolchain. Sole source
# of clang in the image — Debian trixie's default v19 is intentionally not installed.
# update-alternatives maps the unversioned binaries (clangd, clang, clang++,
# clang-format, clang-tidy) to the pinned major version for parity with the
# host (see -notes/linux_host_setup/host_tools.md). The vscode-clangd extension
# on the host bundles v22.1.0; without v22 in the container, attaching VSCode
# to it triggers a version-mismatch warning. update-alternatives priority is
# `${LLVM_VERSION}0` (version × 10), the standard convention so future
# versions interleave cleanly.
# Trust boundary is HTTPS to apt.llvm.org. The repo file is left in /etc/apt/sources.list.d/;
# the runtime firewall doesn't allow apt.llvm.org, so any later `apt-get update` from inside
# a running container would fail to refresh it — install must happen at image build time.
RUN curl -fsSL https://apt.llvm.org/llvm-snapshot.gpg.key \
      | gpg --dearmor -o /usr/share/keyrings/llvm-snapshot.gpg && \
    echo "deb [signed-by=/usr/share/keyrings/llvm-snapshot.gpg] https://apt.llvm.org/trixie/ llvm-toolchain-trixie-${LLVM_VERSION} main" \
      > /etc/apt/sources.list.d/llvm.list && \
    apt-get update && \
    apt-get install -y --no-install-recommends \
      clang-${LLVM_VERSION} clang-format-${LLVM_VERSION} clang-tidy-${LLVM_VERSION} clangd-${LLVM_VERSION} && \
    update-alternatives --install /usr/bin/clang        clang        /usr/bin/clang-${LLVM_VERSION}        ${LLVM_VERSION}0 && \
    update-alternatives --install /usr/bin/clang++      clang++      /usr/bin/clang++-${LLVM_VERSION}      ${LLVM_VERSION}0 && \
    update-alternatives --install /usr/bin/clangd       clangd       /usr/bin/clangd-${LLVM_VERSION}       ${LLVM_VERSION}0 && \
    update-alternatives --install /usr/bin/clang-format clang-format /usr/bin/clang-format-${LLVM_VERSION} ${LLVM_VERSION}0 && \
    update-alternatives --install /usr/bin/clang-tidy   clang-tidy   /usr/bin/clang-tidy-${LLVM_VERSION}   ${LLVM_VERSION}0 && \
    apt-get clean && \
    rm -rf /var/lib/apt/lists/*

# Network: Prefer IPv4 — runtime firewall has no ip6tables rules, so IPv6 out is blocked.
# Without this, tools like uv pick IPv6 from DNS and time out.
# `grep -qF || echo` keeps the append idempotent in case this RUN
# is reordered or split in a future edit; layer caching already makes
# it usually fire once, but the guard is cheap and robust.
RUN grep -qF 'precedence ::ffff:0:0/96 100' /etc/gai.conf \
    || echo 'precedence ::ffff:0:0/96 100' >> /etc/gai.conf

# Neovim: Prebuilt release binary, extracted to /opt and symlinked onto PATH.
# Architecture mapping: 'amd64' → 'x86_64'; 'arm64' stays 'arm64'.
# The extracted dir embeds the arch slug;
# `rm -rf` before extraction leaves exactly one nvim-linux-* dir,
# so the symlink glob resolves unambiguously.
# The `tar -x` with --no-same-owner installs as root owned.
# The `chmod a+rX,a-s` lets dev read and run the tree
# and strips any setuid/setgid the archive carried.
RUN fetch-verified NVIM x86_64 arm64 /tmp/nvim.tar.gz \
        "https://github.com/neovim/neovim/releases/download/v${NVIM_VERSION}/nvim-linux-@ARCH@.tar.gz" && \
    rm -rf /opt/nvim-linux-* && \
    tar --no-same-owner -C /opt -xzf /tmp/nvim.tar.gz && \
    chmod -R a+rX,a-s /opt/nvim-linux-* && \
    ln -sf /opt/nvim-linux-*/bin/nvim /usr/local/bin/nvim && \
    rm /tmp/nvim.tar.gz

# Shell history: Persist /commandhistory mounted as a named volume in compose.yaml
# so history survives container rebuilds.
RUN mkdir /commandhistory \
  && touch /commandhistory/.zsh_history \
  && chown -R dev /commandhistory

# Set `DEVCONTAINER` environment variable to help with orientation
ENV DEVCONTAINER=true

# Mount points: Create workspace/ and config/ directories
RUN mkdir -p /workspace /home/dev/.claude && \
  chown -R dev:dev /workspace /home/dev/.claude

WORKDIR /workspace

# Git-delta: nicer diffs in the terminal.
# Asset names use TARGETARCH unchanged ('amd64', 'arm64').
RUN fetch-verified GIT_DELTA amd64 arm64 /tmp/git-delta.deb \
        "https://github.com/dandavison/delta/releases/download/${GIT_DELTA_VERSION}/git-delta_${GIT_DELTA_VERSION}_@ARCH@.deb" && \
    dpkg -i /tmp/git-delta.deb && \
    rm /tmp/git-delta.deb

# Yazi: terminal file manager for previewing result graphs with sixel/kitty.
# The zip carries just the yazi + ya binaries (glibc-only);
# its preview helpers are runtime shell-outs, allowing selective install.
# The .deb is avoided: it hard-depends several heavy helpers we don't need.
RUN fetch-verified YAZI x86_64 aarch64 /tmp/yazi.zip \
        "https://github.com/sxyazi/yazi/releases/download/v${YAZI_VERSION}/yazi-@ARCH@-unknown-linux-gnu.zip" && \
    unzip -q /tmp/yazi.zip -d /tmp/yazi && \
    install -m 755 -o root -g root /tmp/yazi/*/yazi /tmp/yazi/*/ya /usr/local/bin/ && \
    rm -rf /tmp/yazi.zip /tmp/yazi

# Tree-sitter CLI: Parser development and debugging tool. The release asset is
# a plain gzipped binary (not a tarball). Arch: 'amd64' → 'x64'.
RUN fetch-verified TREE_SITTER x64 arm64 /tmp/tree-sitter.gz \
        "https://github.com/tree-sitter/tree-sitter/releases/download/v${TREE_SITTER_VERSION}/tree-sitter-linux-@ARCH@.gz" && \
    gunzip /tmp/tree-sitter.gz && \
    install -m 755 -o root -g root /tmp/tree-sitter /usr/local/bin/tree-sitter && \
    rm /tmp/tree-sitter

# Vale: Prose linter for documentation (spell, grammar, style).
# SHA-256 verified by fetch-verified against VALE_SHA256_* — the pins are
# read from vale's published <version>_checksums.txt.
# Architecture mapping: 'amd64' → Vale '64-bit'; 'arm64' stays 'arm64'.
RUN fetch-verified VALE 64-bit arm64 /tmp/vale.tar.gz \
        "https://github.com/errata-ai/vale/releases/download/v${VALE_VERSION}/vale_${VALE_VERSION}_Linux_@ARCH@.tar.gz" && \
    tar -xzf /tmp/vale.tar.gz -C /tmp/ vale && \
    install -m 755 -o root -g root /tmp/vale /usr/local/bin/ && \
    rm /tmp/vale.tar.gz /tmp/vale

# Harper-ls: Language-aware prose linter (LSP server, plus a CLI mode).
# Architecture mapping: 'amd64' → 'x86_64'; 'arm64' → 'aarch64'. Project
# config lives in /.harper-ls.json; this image only ships the binary.
RUN fetch-verified HARPER x86_64 aarch64 /tmp/harper-ls.tar.gz \
        "https://github.com/Automattic/harper/releases/download/v${HARPER_VERSION}/harper-ls-@ARCH@-unknown-linux-gnu.tar.gz" && \
    tar -xzf /tmp/harper-ls.tar.gz -C /tmp/ harper-ls && \
    install -m 755 -o root -g root /tmp/harper-ls /usr/local/bin/ && \
    rm /tmp/harper-ls.tar.gz /tmp/harper-ls

# hadolint: Dockerfile linter.
# Single static binary release.
# Architecture mapping: 'amd64' → 'x86_64'; 'arm64' stays.
# Project rules live at /workspace/.hadolint.yaml (suppressions are documented there).
RUN fetch-verified HADOLINT x86_64 arm64 /tmp/hadolint \
        "https://github.com/hadolint/hadolint/releases/download/v${HADOLINT_VERSION}/hadolint-linux-@ARCH@" && \
    install -m 755 -o root -g root /tmp/hadolint /usr/local/bin/hadolint && \
    rm /tmp/hadolint

# shfmt: Shell formatter (mvdan/sh). Single static binary release; arch names
# use TARGETARCH unchanged.
# Pairs with shellcheck — format first to remove style noise, then lint for
# real bugs. See dev_docs/editor_vscode.md for the foxundermoon.shell-format wiring.
RUN fetch-verified SHFMT amd64 arm64 /tmp/shfmt \
        "https://github.com/mvdan/sh/releases/download/v${SHFMT_VERSION}/shfmt_v${SHFMT_VERSION}_linux_@ARCH@" && \
    install -m 755 -o root -g root /tmp/shfmt /usr/local/bin/shfmt && \
    rm /tmp/shfmt

# LTeX-ls-plus: LanguageTool LSP server (community fork of ltex-ls).
# Tarball bundles its own JRE — no separate Java install needed.
# Architecture mapping: 'amd64' → 'x64'; 'arm64' → 'aarch64'.
# Extracted into a dedicated /usr/local/share/ltex-ls-plus/ to avoid stomping
# on a shared parent — the upstream tarball has a top-level './' entry with
# restrictive perms (uid 1001, mode 0700) that tar would apply to whatever dir
# it extracts into.
# The tar --no-same-owner installs as root owned.
# The `chmod a+rX,a-s` reopens read+traverse
# (the 0700 top-level entry would otherwise leave the tree unreadable to dev)
# and strips any setuid/setgid the archive carried.
# A symlink in /usr/local/bin puts the binary on $PATH.
# Project rules live in docs/.ltex/.
RUN fetch-verified LTEX_LS_PLUS x64 aarch64 /tmp/ltex.tar.gz \
        "https://github.com/ltex-plus/ltex-ls-plus/releases/download/${LTEX_LS_PLUS_VERSION}/ltex-ls-plus-${LTEX_LS_PLUS_VERSION}-linux-@ARCH@.tar.gz" && \
    mkdir -p /usr/local/share/ltex-ls-plus && \
    tar --no-same-owner -xzf /tmp/ltex.tar.gz -C /usr/local/share/ltex-ls-plus && \
    chmod -R a+rX,a-s /usr/local/share/ltex-ls-plus && \
    ln -s "/usr/local/share/ltex-ls-plus/ltex-ls-plus-${LTEX_LS_PLUS_VERSION}/bin/ltex-ls-plus" /usr/local/bin/ltex-ls-plus && \
    rm /tmp/ltex.tar.gz

######
USER dev

# Zsh: Default user shell, not sh
ENV SHELL=/bin/zsh

# Zsh: Configure ~/.zshenv sets ZDOTDIR; config lives in ~/.config/zsh/
RUN mkdir -p /home/dev/.config/zsh
COPY --chown=dev:dev docker/home_skel/zshenv /home/dev/.zshenv
COPY --chown=dev:dev docker/home_skel/zshrc /home/dev/.config/zsh/.zshrc

# Vim: Set the default editor and visual
ENV EDITOR=vim
ENV VISUAL=vim
# Vim: Config — ~/.config/vim/vimrc; ~/.vimrc symlinks to it (legacy path)
# Symlink is created first (dangling until the COPY below); merging into the
# COPY layer would require a separate RUN anyway, adding an extra layer.
RUN mkdir -p /home/dev/.config/vim && \
  ln -s /home/dev/.config/vim/vimrc /home/dev/.vimrc
COPY --chown=dev:dev docker/home_skel/vimrc /home/dev/.config/vim/vimrc

# Yazi: theme config + the vendored catppuccin-frappe flavor (softer than the
# default). Just data files (flavor.toml + tmtheme.xml + licenses), copied whole.
COPY --chown=dev:dev docker/home_skel/yazi /home/dev/.config/yazi

# uv: Python package manager. Install uv via pip
# PyPI enforces wheel checksums, avoiding the pipe-to-shell
# trust model of the astral.sh installer. --break-system-packages is required
# (PEP 668) even for --user installs; safe in a container context.
RUN pip3 install --user --break-system-packages --no-cache-dir uv==${UV_VERSION}

# Claude: Install (native installer, not npm). No checksum verification — the installer
# content changes with each release, so the trust boundary is HTTPS to claude.ai.
# Auto-update is disabled (DISABLE_AUTOUPDATER in compose.yaml) to avoid churn
# in short-lived containers; rebuild the image to pick up new versions.
RUN curl -fsSL https://claude.ai/install.sh | bash -s stable
# Installer adds to shell profile; this ENV makes the binary available in Docker image layers
ENV PATH="/home/dev/.local/bin:${PATH}"

# Build timestamp: So Claude can detect stale images
RUN date -Iseconds > /home/dev/.container-build-date

# ── Project-specific: git built from source for host parity ─────────────────
# Debian trixie ships git 2.47; this project's host runs 2.53, and the version
# skew across the bind-mounted .git/ produced divergent index views — see
# /workspace-notes/issues/git-host-container-index-divergence.md.
# /usr/local/bin precedes /usr/bin in PATH, so this shadows the apt-installed
# git for the user's interactive work after install.
#
# Role split: apt's git stays in the image as the build-time tool — anything
# running `git` during image construction (including the steps before this
# one finishes) uses /usr/bin/git 2.47, which is fine because nothing at
# image-build time cares about host-sync version. Source git's intent is
# narrowly the runtime host-container .git/ sync during active editing of
# project code.
#
# Build runs as `dev` (mirroring pikchr below): a tampered tarball can't
# escalate at image-build time, the URL is content-addressed by commit SHA,
# and the tarball is verified against the embedded SHA-256 before make runs.
# Build deps live in the OS-packages block above. NO_GETTEXT skips
# translations; NO_TCLTK skips gitk/git-gui. The `version` file seeds
# GIT-VERSION-GEN so the binary reports the pinned tag without a .git/ tree.
#
# prefix is baked into the binary at compile time (drives sysconfdir for
# `git config --system`, libexec, share paths). Build with the runtime
# prefix `/usr/local` and stage the install tree under DESTDIR=/tmp/git-out
# so the root step below can copy it into place without the binary holding
# a dangling reference to /tmp/git-out after that directory is removed.
RUN mkdir -p /tmp/git-src /tmp/git-out && \
    wget -O /tmp/git.tar.gz "https://github.com/git/git/archive/${GIT_COMMIT}.tar.gz" && \
    echo "${GIT_TARBALL_SHA256}  /tmp/git.tar.gz" | sha256sum -c && \
    tar -xzf /tmp/git.tar.gz -C /tmp/git-src --strip-components=1 && \
    rm /tmp/git.tar.gz && \
    cd /tmp/git-src && \
    echo "${GIT_VERSION}" > version && \
    make -j"$(nproc)" NO_GETTEXT=1 NO_TCLTK=1 \
        prefix=/usr/local DESTDIR=/tmp/git-out all install && \
    cd / && rm -rf /tmp/git-src

# ── Project-specific: pikchr docs CLI ────────────────────────────────────────
# Diagram language by D. Richard Hipp, used by docs/source/_ext/pikchr_directive.py.
# Built from source (drhsqlite/pikchr on GitHub; pikchr.org's Fossil repo isn't
# on the firewall allowlist). Build runs as `dev` so a tampered lemon.c can't
# escalate at image-build time — source is pinned by commit SHA and verified
# with SHA-256 sums. The artefact lands in /tmp/pikchr-out and is moved to
# /usr/local/bin by the root block below; staying out of root for the build
# is the whole point of splitting the step.
COPY --chown=dev:dev docker/scripts/install-pikchr.sh /tmp/install-pikchr.sh
RUN PIKCHR_VERSION=${PIKCHR_VERSION} bash /tmp/install-pikchr.sh /tmp/pikchr-out && \
    rm /tmp/install-pikchr.sh

# ── Project-specific: pre-warm this project's Python dependencies ────────────
# Pre-warm Python dependency cache `~/.cache/uv/` so uv run works offline
# behind the runtime firewall.
# /tmp/py-warmup: a temporary project that needs the same packages we do,
# which triggers their caching.
# --no-install-workspace: skip building the root project AND every workspace
# member (tlt_protocol, ...). Their source trees aren't copied into the
# warmup dir, only pyproject.toml + uv.lock are. So a `uv` install attempt would
# fail to locate the editable package paths. The cache is still populated
# with every pinned third-party wheel.
# --frozen: use uv.lock exactly as committed — no re-resolution, no network
# calls to PyPI beyond downloading the pinned packages. uv lock is intentionally
# omitted: it would re-resolve and discard the result (warmup dir is deleted),
# and --frozen already fails the build if uv.lock is out of sync with pyproject.toml.
COPY --chown=dev:dev pyproject.toml uv.lock /tmp/py-warmup/
RUN cd /tmp/py-warmup && \
    uv sync --frozen --group dev --group docs --no-install-workspace && \
    rm -rf /tmp/py-warmup

# ── Project-specific: PlatformIO firmware toolchain ──────────────────────────
# Install PlatformIO and pre-warm ~/.platformio/ for native builds.
# Runs at image build time before the runtime firewall starts.
# A minimal dummy project triggers the native platform + SCons tool download.
# Offline mode locks out registry.platformio.org at runtime (firewall blocks it).
RUN uv tool install platformio
RUN mkdir -p /tmp/pio-warmup/src && \
    printf '[platformio]\n[env:native]\nplatform = native\n' \
        > /tmp/pio-warmup/platformio.ini && \
    printf 'int main() { return 0; }\n' \
        > /tmp/pio-warmup/src/main.c && \
    cd /tmp/pio-warmup && pio run && \
    rm -rf /tmp/pio-warmup
# Pre-cache googletest globally so pio test works with auto-installation disabled.
# Note: PlatformIO still copies from the global cache into the project on first
# `pio test`, but the network fetch is avoided — important behind the firewall.
# Version should stay in sync with lib_deps comment in platformio.ini.
RUN pio pkg install --global --library "google/googletest @ ^${GOOGLETEST_VERSION}"
# Disable auto-installation and periodic update checks at runtime.
# registry.platformio.org is outside the runtime firewall allowlist.
# Setting check_platformio_interval=0 ironically means "check every command"
# (see maintenance.py:check_platformio_upgrade — gated on time()-interval),
# so use a large value via env var instead. ~273 years between checks.
ENV PLATFORMIO_DISABLE_AUTO_INSTALLATION=1
ENV PLATFORMIO_SETTING_CHECK_PLATFORMIO_INTERVAL=99999

# ── Project-specific: gitlint commit-message validator ──────────────────────
# Installed as a uv tool (separate venv) so it stays off the project's
# pyproject.toml and uv.lock — the commit-msg hook just calls `gitlint`
# directly off PATH. Rules live in .gitlint and .gitlint-rules/ at repo root.
RUN uv tool install gitlint-core

######
USER root

# Git: Install the dev-built tree system-wide. Build ran as `dev` above with
# prefix=/usr/local DESTDIR=/tmp/git-out, so the staged tree mirrors the
# final layout under /tmp/git-out/usr/local/. This step is a trusted
# merge-copy — no compilation, no path collisions with earlier installs
# (git lays down bin/git and friends, libexec/git-core/, share/git-core/,
# share/gitweb/).
# `tar --no-preserve=ownership` installs as root owned, instead of the builds
# dev:dev, a security hole.
RUN cp -a --no-preserve=ownership /tmp/git-out/usr/local/. /usr/local/ && \
    rm -rf /tmp/git-out && \
    /usr/local/bin/git --version

# git-absorb: apt drops the helper into Debian's git exec-path
# (/usr/lib/git-core/), which the source-built git above doesn't search —
# its exec-path is /usr/local/libexec/git-core, and /usr/local/bin shadows
# /usr/bin on PATH. Symlink onto PATH so `git absorb` resolves again.
RUN ln -s /usr/lib/git-core/git-absorb /usr/local/bin/git-absorb && \
    git absorb --version

# Pikchr: Install the dev-built binary system-wide. Build ran as `dev` above;
# this step is a trusted file copy with no compilation, so root is safe here.
RUN install -m 755 -o root -g root /tmp/pikchr-out/pikchr /usr/local/bin/pikchr && \
    rm -rf /tmp/pikchr-out

# Firewall: Copy setup script (root-owned, sudo-allowed)
COPY docker/scripts/init-firewall.sh /usr/local/bin/
# `visudo -c` validates the final file at build time. Currently the
# entry is a static literal so a syntax error is unlikely, but a
# future edit that introduces a build-arg or typo could break sudo
# container-wide; failing the image build is preferable to shipping a
# broken sudoers config.
# chmod 0755, not the source's 0775: drop the needless group-write bit on the
# sudo'd script.
RUN chmod 0755 /usr/local/bin/init-firewall.sh && \
  echo "dev ALL=(root) NOPASSWD: /usr/local/bin/init-firewall.sh" > /etc/sudoers.d/dev-firewall && \
  chmod 0440 /etc/sudoers.d/dev-firewall && \
  visudo -c -f /etc/sudoers.d/dev-firewall

# Reclaim /usr/local/bin to root, even though the base image ships it root:root.
# Directory write, not the file's mode, is what lets dev replace a root-owned
# sudo'd script there, so the directory's owner is the real control. Pinning it
# fails the build closed if a later step (or a dev-run CLI packager) chowns it.
RUN chown root:root /usr/local/bin && chmod 755 /usr/local/bin

######
USER dev

# Git-delta: For easy change viewing in terminal
RUN git config --global core.pager delta && \
    git config --global interactive.diffFilter "delta --color-only" && \
    git config --global delta.navigate true && \
    git config --global delta.side-by-side true

# Final security check: a regression test, not bullet-proof.
# Run last and as `dev`, so each of the script's checks sees what the real
# user can do after every install. See the script header for the invariant
# and per-check rationale.
COPY --chown=dev:dev docker/scripts/security-guard.sh /tmp/security-guard.sh
RUN bash /tmp/security-guard.sh && rm /tmp/security-guard.sh
