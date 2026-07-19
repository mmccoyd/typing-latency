# syntax=docker/dockerfile:1

# Aspects of this are tagged for why they are here, which is multi axis:
#   -   Base or project: Specialized to this workload, or not
#       -   Base: Minimal any dev box needs
#           -   All: git, shell script linting, basic spelling and grammar
#           -   Human: vim, yazi, (maybe nvim w/ treesitter)
#       -   Proj: Google test, Pikchr, project specific linters, heavy grammar.
#   -   For: human, ai, all:
#       -   All: git, formatters, lint tools, ...
#       -   Human: Generic dev box human tools: vim, nvim.
#       -   AI: because an AI is the user: /etc/claude-managed, .claude, CLAUDE.md.
#   -   Reach: internal vs external: Almost always an AI distinction.
#       -   Int: Running well inside. The default, and left blank.
#       -   Ext: The protection boundary to the outside. Almost always AI.

# Pinned versions — global ARGs so each build stage can bring the ones it needs
# into scope with a bare `ARG NAME` re-declaration (which inherits the default
# below). Kept together here as the one place to bump.
#
# Git:                                              (base-all)
# pinned by commit SHA + tarball SHA-256 (the URL is content-addressed at
# GitHub) so the build is immune to force-moved tags. GIT_VERSION is the tag's
# human label, used only to seed the `version` file GIT-VERSION-GEN reads. To
# bump: resolve the new tag's commit, refetch tarball, recompute SHA-256.
ARG GIT_VERSION=2.53.0
ARG GIT_COMMIT=67ad42147a7acc2af6074753ebd03d904476118f
ARG GIT_TARBALL_SHA256=89b73762be55037144c92eaf5d0657b644330770f66c584c1ba2e7b90b6218cf
#
# LLVM/clang: pinned to 22 for host clangd parity   (proj-all)
# (installed from apt.llvm.org), used for project analysis tools.
ARG LLVM_VERSION=22
# Googletest: C++ unit-test framework.              (proj-all)
ARG GOOGLETEST_VERSION=1.17.0
# uv: Python package and venv manager.              (proj-all)
ARG UV_VERSION=0.11.16

# ═══════════════════════════════════════════════════════════════════════════
# base — shared foundation: dev user, companion mounts, OS packages, and the
# C/C++ build toolchain the source-build stages compile against. The final
# image and both build stages all derive from this layer, so the apt work
# (including the resident git build deps) happens exactly once.
# ═══════════════════════════════════════════════════════════════════════════
FROM debian:trixie-slim AS base

# Default shell for RUN: bash with -o pipefail so a piped step that
# fails (curl | bash, gpg --dearmor, etc.) fails the build instead of
# being masked by the final command's success. /bin/bash is in
# trixie-slim's base layer; this only changes RUN's shell, not /bin/sh.
SHELL ["/bin/bash", "-o", "pipefail", "-c"]

# Time zone
ARG TZ
ENV TZ="$TZ"

# Architecture: TARGETARCH (amd64, arm64, etc.) auto-populated by BuildKit
# — same values as dpkg --print-architecture. Available in any RUN as $TARGETARCH
# once re-declared with a bare `ARG TARGETARCH` in the stage that reads it.

# Dev user: Create (uid/gid 1000)                           (base-all)
RUN groupadd --gid 1000 dev && \
  useradd --uid 1000 --gid 1000 --shell /bin/zsh --create-home dev

# Companion mount points:                                   (base-all)
# Pre-create owned by dev. A fresh named volume
# inherits dev:dev ownership on first mount because Docker copies the
# image directory's contents and metadata into an empty volume. This
# removes the need for a runtime root chown on the released-default
# config. Bind-mount setups still rely on the host directory's uid
# matching dev (uid 1000) — see docs/companion_mounts_perms.md for the
# rare mismatch case and a manual fallback recipe.
RUN mkdir -p /workspace-notes /workspace-util && \
  chown dev:dev /workspace-notes /workspace-util

# apt-using RUNs clean up with apt; tarball RUNs don't.

# OS packages
# All packages in a single layer — one update, grouped installs, one cleanup
RUN <<EOF
set -e
# Slim images strip /usr/share/doc/* — preserve fzf shell integration before apt runs
echo 'path-include /usr/share/doc/fzf/examples/*' > /etc/dpkg/dpkg.cfg.d/fzf-keep-examples
apt-get update

# Shell and basic tools                                     (base-all)
apt-get install -y --no-install-recommends \
  curl wget ca-certificates less git-absorb procps sudo tzdata locales \
  zsh fzf man-db unzip gnupg2 jq \
  ripgrep fd-find

# Basic human tools                                         (base-human)
apt-get install -y --no-install-recommends \
  nano vim

# Preview and navigation helpers, Yazi, not already above:  (base-all)
# -   file (MIME detection that routes previews)
# -   zoxide (directory jumping)
# -   7zip (archive browsing).
# The heavier helpers are skipped:
# ffmpeg, imagemagick, poppler-utils, and the X/Wayland clipboard tools.
apt-get install -y --no-install-recommends \
  file zoxide 7zip

# Shell linting                                             (base-all)
# Shellcheck is a static analyzer for sh/bash scripts.
# Picked up automatically by the VS Code timonwong.shellcheck extension and
# by Neovim's bash-language-server, both of which find it on PATH. See
# dev_docs/editor_vscode.md and dev_docs/editor_nvim_*.md.
apt-get install -y --no-install-recommends \
  shellcheck

# Networking and firewall                                   (base-ai-ext)
apt-get install -y --no-install-recommends \
  nftables iproute2 dnsutils aggregate

# C++ development — project-specific (firmware)             (proj-all)
# Omit for non-C++ containers.
# clang/clang-format/clang-tidy/clangd are NOT installed here — they come from
# apt.llvm.org at v22 below, for parity with host (see notes/linux_host_setup).
apt-get install -y --no-install-recommends \
  build-essential cmake ninja-build \
  gdb lldb bear ccache valgrind

# Python development                                        (proj-all)
apt-get install -y --no-install-recommends \
  python3 python3-pip python3-venv python3-dev

# Git source-build deps —                                   (base-all)
# consumed by the git-build stage below. Apt's git
# (above) handles every build-time `git` invocation; the source build is for
# runtime host-container .git/ sync only. Kept resident in the image (not
# purged) — they're general C dev headers and fit a C/C++ container's posture.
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

# End of base with core OS (deb) packages

# ═══════════════════════════════════════════════════════════════════════════
# git-build — compile git 2.53 from source for host parity.         (base-all)
# Git is the transport layer that moves work in and out of the machine.
#
# Debian trixie ships git 2.47; this project's host runs 2.53, and the version
# skew across the bind-mounted .git/ produced divergent index views (see
# /workspace-notes/issues/git-host-container-index-divergence.md). The apt `git`
# package is deliberately left uninstalled, avoiding any ambiguity over which
# git is active: the copied-in 2.53 is the image's only git, matching the host.
#
# Integrity rests on the pin, not the uid: the tarball URL is content-addressed
# by commit SHA and the download is checked against GIT_TARBALL_SHA256 before
# make runs. Isolation rests on the stage: this whole stage is discarded, and
# only the explicitly copied, root-owned tree reaches the final image (see the
# COPY --from=git-build below). USER dev is defense-in-depth on top of those two
# controls, keeping a tampered build unprivileged within the stage.
#
# NO_GETTEXT skips translations; NO_TCLTK skips gitk/git-gui. The `version` file
# seeds GIT-VERSION-GEN so the binary reports the pinned tag without a .git/
# tree. prefix=/usr/local is baked in at compile time (drives sysconfdir for
# `git config --system`, libexec, share paths); DESTDIR stages the install tree
# under /tmp/git-out, isolated from base's own /usr/local, so the COPY grafts
# only git's files into place.
FROM base AS git-build
# SHELL doesn't carry across FROM; re-assert bash + pipefail so the
# sha256sum pipe below fails the build on a bad download.
SHELL ["/bin/bash", "-o", "pipefail", "-c"]
ARG GIT_VERSION
ARG GIT_COMMIT
ARG GIT_TARBALL_SHA256
USER dev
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

# ═══════════════════════════════════════════════════════════════════════════
# pikchr-build — compile the pikchr diagram CLI from source         (proj-all)
# (used by docs/source/_ext/pikchr_directive.py).
# Built from drhsqlite/pikchr on GitHub
# because pikchr.org's Fossil repo isn't on the firewall allowlist. Same trust
# split as git-build: the source is pinned by commit SHA and SHA-256-verified
# inside the script, the stage is discarded, and only the built binary reaches
# the final image (root-owned) via the COPY --from=pikchr-build below. USER dev
# keeps a tampered lemon.c unprivileged within the stage.
FROM base AS pikchr-build
# SHELL doesn't carry across FROM; re-assert bash + pipefail for parity
# with the other stages' RUN contract.
SHELL ["/bin/bash", "-o", "pipefail", "-c"]
USER dev
RUN --mount=type=bind,source=docker/scripts/tool_installs/pikchr.sh,target=/tmp/install.sh \
    bash /tmp/install.sh /tmp/pikchr-out

# ═══════════════════════════════════════════════════════════════════════════
# final — the shipped image: dev tooling, the project layer (uv/PlatformIO/
# gitlint warmups), the source-build artifacts, then the security coda.
# ═══════════════════════════════════════════════════════════════════════════
# Building on base, and ultimately adding the git and pikchr build stage results
FROM base AS final
# SHELL doesn't carry across FROM; re-assert bash + pipefail so the piped
# RUNs below (LLVM key import, Claude installer) fail closed.
SHELL ["/bin/bash", "-o", "pipefail", "-c"]
ARG LLVM_VERSION
ARG GOOGLETEST_VERSION
ARG UV_VERSION
ARG TARGETARCH

# Tool installs factored out to scripts/tool_installs/, where pins live:
# vale, tree-sitter, harper, hadolint, shfmt, lazygit, git-delta, yazi,
# nvim, ltex (release binaries), and pikchr (built in the stage above).
# See that dir's README.

# Download helper:                                              (base-all)
# `fetch-verified <prefix> <amd64-slug> <arm64-slug> <dest> <url>`
# fetches a release asset and verifies it against the per-arch SHA-256 pins
# in each tool's script (read from the build env as <prefix>_SHA256_AMD64/_ARM64).
# Kept on PATH so every GitHub-release install below shares one verify path.
COPY --chmod=755 docker/scripts/fetch-verified.sh /usr/local/bin/fetch-verified

# Lazygit: terminal Git UI.                                     (base-human)
# Installs from a script (see scripts/tool_installs/).
RUN --mount=type=bind,source=docker/scripts/tool_installs/lazygit.sh,target=/tmp/install.sh \
    bash /tmp/install.sh

# LLVM: Add apt.llvm.org repo and install pinned clang toolchain. (proj-all)
# Sole source of clang in the image:
# Debian trixie's default v19 is intentionally not installed.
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

# Network: Prefer IPv4                                          (base-ai-ext)
# — runtime firewall has no ip6tables rules so IPv6 out is blocked.
# Without this, tools like uv pick IPv6 from DNS and time out.
# `grep -qF || echo` keeps the append idempotent in case this RUN
# is reordered or split in a future edit; layer caching already makes
# it usually fire once, but the guard is cheap and robust.
RUN grep -qF 'precedence ::ffff:0:0/96 100' /etc/gai.conf \
    || echo 'precedence ::ffff:0:0/96 100' >> /etc/gai.conf

# Neovim: in-container editor.                                  (base-human)
# Installs from a script (see scripts/tool_installs/).
RUN --mount=type=bind,source=docker/scripts/tool_installs/nvim.sh,target=/tmp/install.sh \
    bash /tmp/install.sh

# Shell history: Persist /commandhistory                        (base-all)
# mounted as a named volume in compose.yaml
# so history survives container rebuilds.
RUN mkdir /commandhistory \
  && touch /commandhistory/.zsh_history \
  && chown -R dev /commandhistory

# Set `DEVCONTAINER` environment variable to help orientation   (base-ai)
ENV DEVCONTAINER=true

# Mount points: Create workspace/ and config/ directories       (base-ai)
RUN mkdir -p /workspace /home/dev/.claude && \
  chown -R dev:dev /workspace /home/dev/.claude

WORKDIR /workspace

# Git-delta: nicer terminal diffs.                              (base-all)
# Installs from a script (see scripts/tool_installs/).
RUN --mount=type=bind,source=docker/scripts/tool_installs/git-delta.sh,target=/tmp/install.sh \
    bash /tmp/install.sh

# ── Tool installs via scripts/tool_installs/ ────────────────────────────────
# These tools each install from their own script, bind-mounted (no COPY layer)
# and mounted individually so editing one invalidates only that tool's layer.
# Pins live in each script; see scripts/tool_installs/README.md for the pattern.

# Yazi: terminal file manager (also good for image preview)         (base-human)
RUN --mount=type=bind,source=docker/scripts/tool_installs/yazi.sh,target=/tmp/install.sh \
    bash /tmp/install.sh

# Tree-sitter: parser CLI.                                          (base-human)
RUN --mount=type=bind,source=docker/scripts/tool_installs/tree-sitter.sh,target=/tmp/install.sh \
    bash /tmp/install.sh

# Vale: prose linter.                                               (proj-all)
RUN --mount=type=bind,source=docker/scripts/tool_installs/vale.sh,target=/tmp/install.sh \
    bash /tmp/install.sh

# Harper-ls: language-aware prose linter (LSP, plus CLI).           (base-all)
RUN --mount=type=bind,source=docker/scripts/tool_installs/harper.sh,target=/tmp/install.sh \
    bash /tmp/install.sh

# hadolint: Dockerfile linter.                                      (base-all)
RUN --mount=type=bind,source=docker/scripts/tool_installs/hadolint.sh,target=/tmp/install.sh \
    bash /tmp/install.sh

# shfmt: shell formatter.                                           (base-all)
RUN --mount=type=bind,source=docker/scripts/tool_installs/shfmt.sh,target=/tmp/install.sh \
    bash /tmp/install.sh

# LTeX-ls-plus: LanguageTool LSP server.                            (proj-all)
# Installs from a script (see scripts/tool_installs/).
RUN --mount=type=bind,source=docker/scripts/tool_installs/ltex.sh,target=/tmp/install.sh \
    bash /tmp/install.sh

######
USER dev

# Zsh: Default user shell, not sh
ENV SHELL=/bin/zsh

# Zsh: Configure ~/.zshenv sets ZDOTDIR;                            (base-ai)
# config lives in ~/.config/zsh/
RUN mkdir -p /home/dev/.config/zsh
COPY --chown=dev:dev docker/home_skel/zshenv /home/dev/.zshenv
COPY --chown=dev:dev docker/home_skel/zshrc /home/dev/.config/zsh/.zshrc

# Vim: Set the editor and visual editor system wide default         (base-human)
# home_skel overrides this for dev
ENV EDITOR=vim
ENV VISUAL=vim
# Vim config
# Config in ~/.config/vim/, sym link to it from (legacy) ~/.vimrc
COPY --chown=dev:dev docker/home_skel/vim /home/dev/.config/vim
RUN ln -s /home/dev/.config/vim/vimrc /home/dev/.vimrc

# Yazi: theme config + the vendored catppuccin-frappe flavor        (base-human)
# (softer than the default).
# Just data files (flavor.toml + tmtheme.xml + licenses), copied whole.
COPY --chown=dev:dev docker/home_skel/yazi /home/dev/.config/yazi

# uv: Python package manager. Install uv via pip                    (proj-all)
# PyPI enforces wheel checksums, avoiding the pipe-to-shell
# trust model of the astral.sh installer. --break-system-packages is required
# (PEP 668) even for --user installs; safe in a container context.
RUN pip3 install --user --break-system-packages --no-cache-dir uv==${UV_VERSION}

# Claude: Install (native installer, not npm).                      (base-ai)
# No checksum verification — the installer content changes with each release,
# so the trust boundary is HTTPS to claude.ai.
# Auto-update is disabled (DISABLE_AUTOUPDATER in compose.yaml) to avoid churn
# in short-lived containers; rebuild the image to pick up new versions.
RUN curl -fsSL https://claude.ai/install.sh | bash -s stable
# Installer adds to shell profile; this ENV makes the binary available in Docker image layers
ENV PATH="/home/dev/.local/bin:${PATH}"

# Build timestamp: So Claude can detect stale images                (base-ai)
RUN date -Iseconds > /home/dev/.container-build-date

# ── Project-specific: pre-warm project's Python dependencies ────  (proj-all)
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

# ── Project-specific: PlatformIO firmware toolchain ──────────────  (proj-all)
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

# ── gitlint commit-message validator ──────────────────────        (base-all)
# Installed as a uv tool (separate venv) so it stays off the project's
# pyproject.toml and uv.lock — the commit-msg hook just calls `gitlint`
# directly off PATH. Rules live in .gitlint and .gitlint-rules/ at repo root.
RUN uv tool install gitlint-core

######
USER root

# Git: graft source-built tree from git-build stage into place.     (base-all)
# --chown=root:root forces root ownership (the stage built it as dev) — the
# security-critical bit, since /usr/local/bin is root-controlled. It's also the
# image's only git: the apt `git` package isn't installed, and this is the first
# `git` to reach PATH, so no build step before this COPY relies on it. The
# staged tree is git's own files only (bin/git
# and friends, libexec/git-core/, share/git-core/, share/gitweb/) — DESTDIR kept
# it isolated in the build stage, so this grafts cleanly with no path collisions.
COPY --from=git-build --chown=root:root /tmp/git-out/usr/local/ /usr/local/
RUN /usr/local/bin/git --version

# git-absorb: apt drops the helper into Debian's git exec-path      (base-all)
# (/usr/lib/git-core/), which the source-built git above doesn't search —
# its exec-path is /usr/local/libexec/git-core, and /usr/local/bin shadows
# /usr/bin on PATH. Symlink onto PATH so `git absorb` resolves again.
RUN ln -s /usr/lib/git-core/git-absorb /usr/local/bin/git-absorb && \
    git absorb --version

# Pikchr: install the binary built in the pikchr-build stage.       (proj-all)
# --chown=root:root
# + --chmod=755 land it root-owned and executable in the root-controlled bin,
# replacing the old build-as-dev + root install(1) handoff.
COPY --from=pikchr-build --chown=root:root --chmod=755 /tmp/pikchr-out/pikchr /usr/local/bin/pikchr

# Firewall: Copy setup script (root-owned, sudo-allowed)            (base-ai-ext)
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

# Reclaim /usr/local/bin to root,                                  (base-ai-ext)
# even though the base image ships it root:root.
# Directory write, not the file's mode, is what lets dev replace a root-owned
# sudo'd script there, so the directory's owner is the real control. Pinning it
# fails the build closed if a later step (or a dev-run CLI packager) chowns it.
RUN chown root:root /usr/local/bin && chmod 755 /usr/local/bin

######
USER dev

# Git-delta: For easy change viewing in terminal                    (base-all)
RUN git config --global core.pager delta && \
    git config --global interactive.diffFilter "delta --color-only" && \
    git config --global delta.navigate true && \
    git config --global delta.side-by-side true

# Final security check: a regression test, not bullet-proof.        (base-ai-ext)
# Run last and as `dev`, so each of the script's checks sees what the real
# user can do after every install. See the script header for the invariant
# and per-check rationale.
COPY --chown=dev:dev docker/scripts/security-guard.sh /tmp/security-guard.sh
RUN bash /tmp/security-guard.sh && rm /tmp/security-guard.sh
