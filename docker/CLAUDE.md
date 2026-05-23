# Dev container

**Scope:** Dockerfile, scripts, hooks, lifecycle commands, and
`compose.yaml` settings.

## Purpose

This dev container is a Claude Code sandbox for **C++ and Python** development. It's not a Node/JavaScript project. It runs as user `dev` on a `debian:trixie-slim` base image.

## Origin and migration

This started as [Anthropic's default Node-based Claude Code devcontainer](https://github.com/anthropics/claude-code). It has been progressively migrated:

- Base image migrated from `node:20` to `debian:trixie-slim`; user renamed from `node` to `dev`
- Claude Code is installed via the native installer (`curl -fsSL https://claude.ai/install.sh | bash`), not `npm install -g`
- C++ toolchain added: `clang`, `clangd`, `cmake`, `ninja`, `gdb`, `lldb`, `valgrind`, `ccache`, `bear`
- Python toolchain added: `uv` (package/venv manager), system `python3` as bootstrap
- `git-delta` installed natively from GitHub releases (not npm)
- Firewall (`init-firewall.sh`) restricts outbound network access to an allowlist
- Lifecycle moved from VSCode Dev Containers to plain `docker compose`; `devcontainer.json` was removed so VSCode no longer offers "Reopen in Container." Daily entry is via the `tlt` wrapper at the repo root. See `dev_docs/container_use.md`.
- Host Docker daemon moved from Docker Desktop to `rootful` `docker-ce`;
  the container's `dev` user shares `uid` 1000 with the host user,
  so bind mounts are writable from both sides without `idmap` or chown workarounds.
  See `README.md` for the security posture.

## Toolchain stance

This is a curated toolchain that *starts* from `debian:trixie-slim`,
not a stock distro with a few selected pins.
Several tools are pinned for parity with the host
(LLVM 22 from `apt.llvm.org` matches the host VS Code's bundled clangd;
git is built from source at the host's pinned version
to avoid bind-mount index divergence),
and the rest are reproducibility pins frozen for deterministic rebuilds.
The full pin set lives in the `ARG` block at the top of the `Dockerfile`,
with parity reasons enumerated in `docs/container_config_setup.md`.

## Claude Code versioning

Auto-update is off (`DISABLE_AUTOUPDATER=1`) to avoid start up churn in short-lived containers. The Claude version is pinned to whatever was current when the image was built. The build date is recorded in `/home/dev/.container-build-date`.

**Staleness check:** If the user reports issues that could be version-related, or at the start of a session where it seems relevant, check the build date:

```bash
cat /home/dev/.container-build-date
```

If the image is more than two weeks old, suggest rebuilding the container to pick up a fresh Claude install. The release channel should be set to `stable` via Claude settings (`autoUpdatesChannel`).

## What to avoid

- Don't introduce npm packages or Node scripts to solve problems that have native solutions
- Don't assume this is a JavaScript/TypeScript project
- Don't attempt runtime edits to `/workspace/.claude/` or `/workspace/docker/hooks/` — both are mounted read-only by `compose.yaml`. Edit from the host instead.

## Agent conventions

Commit format, rebasing rules, and the before-committing checklist live in `.claude/CLAUDE.md`.

## Documentation files

The `docker/` directory contains documentation that must stay in sync with
the config and scripts it describes. When modifying a file, check whether any of
these docs need updating and suggest the change:

| Doc | Describes |
|-----|-----------|
| `README.md` | developer orientation — workspace layout, notes folder setup |
| `docs/container_config_setup.md` | `compose.yaml` / Dockerfile config reference |
| `FIREWALL.md` | `init-firewall.sh` rules, domain allowlist, start up sequence |
| `docs/FIREWALL_HARDENING_WHY.md` | design rationale vs. Anthropic upstream |
| `OAUTH_LOGIN.md` | Claude Code OAuth login flow and token persistence |
| `CLAUDE.md` | this file — dev environment overview for agents |

## Tooling summary

| Layer | Tools |
|---|---|
| Shell | zsh, fzf, ripgrep, fd, ranger |
| C++ | clang/clangd, cmake, ninja, gdb, lldb, valgrind, ccache, bear, clang-format, clang-tidy, platformio |
| Python | uv, python3 (system bootstrap) |
| Git | git, gh, git-delta, git-absorb, gitlint (commit-msg hook) |
| Docs | vale, harper-ls, ltex-ls-plus (prose linters) |
| Shell + Dockerfile linting | shellcheck, shfmt, hadolint (pre-commit + Claude PostToolUse hooks) |
| Editor | vim (default), Neovim (light-duty in-container; host VSCode/Neovim edits via the bind mount) |
| Network | nftables firewall, allowlist only egress |
