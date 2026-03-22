# syntax=docker/dockerfile:1
FROM debian:trixie-slim

ARG TZ
ENV TZ="$TZ"

# Pinned tool versions — update here when bumping dependencies
ARG GIT_DELTA_VERSION=0.18.2
ARG ZSH_IN_DOCKER_VERSION=1.2.0
ARG GOOGLETEST_VERSION=1.17.0
ARG UV_VERSION=0.10.12

# Create dev user (uid/gid 1000)
RUN groupadd --gid 1000 dev && \
  useradd --uid 1000 --gid 1000 --shell /bin/zsh --create-home dev

# All packages in a single layer — one update, grouped installs, one cleanup
RUN <<EOF
set -e
apt-get update

# Shell and basic tools
apt-get install -y --no-install-recommends \
  curl wget ca-certificates less git procps sudo tzdata locales \
  zsh fzf man-db unzip gnupg2 jq \
  nano vim ripgrep fd-find gh

# Networking and firewall
apt-get install -y --no-install-recommends \
  iptables ipset iproute2 dnsutils aggregate

# C++ development
apt-get install -y --no-install-recommends \
  build-essential cmake ninja-build \
  clang clang-format clang-tidy clangd \
  gdb lldb bear ccache valgrind

# Python development
apt-get install -y --no-install-recommends \
  python3 python3-pip python3-venv python3-dev

apt-get clean
rm -rf /var/lib/apt/lists/*

# Debian packages fd-find as fdfind to avoid a name conflict
ln -s "$(which fdfind)" /usr/local/bin/fd

# Generate locale so bash doesn't warn on every invocation
sed -i 's/# en_US.UTF-8 UTF-8/en_US.UTF-8 UTF-8/' /etc/locale.gen
locale-gen
EOF

# Prefer IPv4 — runtime firewall has no ip6tables rules, so IPv6 outbound is blocked.
# Without this, tools like uv pick IPv6 from DNS and time out.
RUN echo 'precedence ::ffff:0:0/96 100' >> /etc/gai.conf

# Persist shell history. /commandhistory is mounted as a named volume in devcontainer.json
# so history survives container rebuilds.
RUN mkdir /commandhistory \
  && touch /commandhistory/.zsh_history \
  && chown -R dev /commandhistory

# Set `DEVCONTAINER` environment variable to help with orientation
ENV DEVCONTAINER=true

# Create workspace and config directories and set permissions
RUN mkdir -p /workspace /home/dev/.claude && \
  chown -R dev:dev /workspace /home/dev/.claude

WORKDIR /workspace

# Install git-delta. No checksum verification — delta does not publish a SHA256SUMS
# file with its releases (releases roughly every 1-3 months). Trust boundary is HTTPS
# to github.com, which is already an unconditional trust boundary for this image
# (GitHub IP ranges are in the firewall allowlist and git itself fetches from
# github.com without per-object verification).
RUN wget "https://github.com/dandavison/delta/releases/download/${GIT_DELTA_VERSION}/git-delta_${GIT_DELTA_VERSION}_${TARGETARCH}.deb" && \
  dpkg -i "git-delta_${GIT_DELTA_VERSION}_${TARGETARCH}.deb" && \
  rm "git-delta_${GIT_DELTA_VERSION}_${TARGETARCH}.deb"

# Set up non-root user
USER dev

# Configure git-delta as the default git pager
RUN git config --global core.pager delta && \
    git config --global interactive.diffFilter "delta --color-only" && \
    git config --global delta.navigate true && \
    git config --global delta.side-by-side true

# Set the default shell to zsh rather than sh
ENV SHELL=/bin/zsh

# Set the default editor and visual
ENV EDITOR=vim
ENV VISUAL=vim

# Default zsh powerline10k theme
RUN sh -c "$(wget -O- https://github.com/deluan/zsh-in-docker/releases/download/v${ZSH_IN_DOCKER_VERSION}/zsh-in-docker.sh)" -- \
  -p git \
  -p fzf \
  -a "source /usr/share/doc/fzf/examples/key-bindings.zsh" \
  -a "source /usr/share/doc/fzf/examples/completion.zsh" \
  -a "export HISTFILE=/commandhistory/.zsh_history" \
  -a "HISTSIZE=10000" \
  -a "SAVEHIST=10000" \
  -a "bindkey -v" \
  -x

# Install Claude (native installer, not npm). No checksum verification — the installer
# content changes with each release, so the trust boundary is HTTPS to claude.ai.
# Auto-update is disabled (DISABLE_AUTOUPDATER in devcontainer.json) to avoid churn
# in short-lived containers; rebuild the image to pick up new versions.
RUN curl -fsSL https://claude.ai/install.sh | bash -s stable
# Installer adds to shell profile; this ENV makes the binary available in Docker image layers
ENV PATH="/home/dev/.local/bin:${PATH}"

# Install uv via pip — PyPI enforces wheel checksums, avoiding the pipe-to-shell
# trust model of the astral.sh installer. --break-system-packages is required on
# Bookworm (PEP 668) even for --user installs; safe in a container context.
RUN pip3 install --user --break-system-packages uv==${UV_VERSION}

# Pre-warm Python dependency cache so uv run works offline behind the runtime firewall.
# --no-install-project skips building the project package itself (src/ not in image).
# --frozen: use uv.lock exactly as committed — no re-resolution, no network
# calls to PyPI beyond downloading the pinned packages. uv lock is intentionally
# omitted: it would re-resolve and discard the result (warmup dir is deleted),
# and --frozen already fails the build if uv.lock is out of sync with pyproject.toml.
COPY --chown=dev:dev pyproject.toml uv.lock /tmp/py-warmup/
RUN cd /tmp/py-warmup && \
    uv sync --frozen --group dev --group docs --no-install-project && \
    rm -rf /tmp/py-warmup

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

# Record build timestamp so Claude can detect stale images
RUN date -Iseconds > /home/dev/.container-build-date

# Copy and set up firewall script
COPY .devcontainer/init-firewall.sh /usr/local/bin/
USER root
RUN chmod +x /usr/local/bin/init-firewall.sh && \
  echo "dev ALL=(root) NOPASSWD: /usr/local/bin/init-firewall.sh" > /etc/sudoers.d/dev-firewall && \
  chmod 0440 /etc/sudoers.d/dev-firewall
USER dev
