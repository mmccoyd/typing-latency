# syntax=docker/dockerfile:1
FROM debian:trixie-slim

ARG TZ
ENV TZ="$TZ"

# Pinned tool versions — update here when bumping dependencies
ARG GIT_DELTA_VERSION=0.18.2
ARG ZSH_IN_DOCKER_VERSION=1.2.0

# Create dev user (uid/gid 1000)
RUN groupadd --gid 1000 dev && \
  useradd --uid 1000 --gid 1000 --shell /bin/zsh --create-home dev

# All packages in a single layer — one update, grouped installs, one cleanup
RUN <<EOF
set -e
apt-get update

# Shell and basic tools
apt-get install -y --no-install-recommends \
  curl wget ca-certificates less git procps sudo tzdata \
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
EOF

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

# Default powerline10k theme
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

# Record build timestamp so Claude can detect stale images
RUN date -Iseconds > /home/dev/.container-build-date

# Copy and set up firewall script
COPY init-firewall.sh /usr/local/bin/
USER root
RUN chmod +x /usr/local/bin/init-firewall.sh && \
  echo "dev ALL=(root) NOPASSWD: /usr/local/bin/init-firewall.sh" > /etc/sudoers.d/dev-firewall && \
  chmod 0440 /etc/sudoers.d/dev-firewall
USER dev
