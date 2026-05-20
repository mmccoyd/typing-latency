# Dev container

Claude Code sandbox for C++ and Python development of the Typing Latency Tester.

## What it provides

- **C++ toolchain:** clang, clangd, cmake, ninja, gdb, lldb, valgrind, ccache, PlatformIO
- **Python toolchain:** uv (package/venv manager), Python 3.14+
- **Git:** git, gh, git-delta (side-by-side diffs), commit hooks
- **Shell:** zsh, fzf, ripgrep, fd
- **Network:** nftables firewall with allowlist only egress
- **Claude Code:** preinstalled, auto-update off (rebuild to update)

Container has no credentials for privileged ssh access elsewhere.
Project code comes in via the bind mounts and is sent upstream by the host.

The effect the agent in the container can have on the code is limited
by restricting the agent's git and shell actions.
In our local use case,
the host is a dedicated Linux development machine 
with credentials only for a local intermediate git server.

Container's git identity comes from host environment variables,
GIT_AUTHOR_NAME and GIT_AUTHOR_EMAIL.

See the repo root `README_DEV.md` for Python usage, type checking, and venv details.

## Workspace layout

| Path | Source | Contents |
|------|--------|----------|
| `/workspace` | Host bind mount | Main project repo |
| `/workspace-notes` | `tlt-notes` volume (default) | Working notes — bind to a host folder via `.env` (see below) |
| `/workspace-util` | `tlt-util` volume (default) | Utility code — bind to a host folder via `.env` (read-only when bound; see below) |
| `/home/dev/.claude` | `tlt-claude-config` volume | Claude auth and config (persists across rebuilds) |
| `/commandhistory` | `tlt-commandhistory` volume | Shell history (persists across rebuilds) |

The container runs through `docker compose`, entered from a host
terminal via the `./tlt` wrapper at the repo root (`./tlt up -d`,
`./tlt exec dev zsh`). The host editor — VSCode, Neovim, or
otherwise — opens the project folder directly, with no server
inside the container. See `dev_docs/container_use.md` for the full
daily flow.

## Companion notes or utility folder

`/workspace-notes` is for working notes, research, and issue analysis shared
with AI agents during development. By default, it uses a `tlt-notes` named
volume — functional but ephemeral (lost when you `docker volume rm` it).
`/workspace-util` is for any utility code not in the repo, with the same
default.

For a persistent setup backed by a host folder (with its own git history,
editable from the host):

1. Create a folder on your host and initialize it:
   ```bash
   mkdir /path/to/your/notes-folder
   cd /path/to/your/notes-folder
   git init
   ```

2. Add starter files — `README.md`, `AGENTS.md`, and `CLAUDE.md`:

   **README.md:**
   ```markdown
   # Project notes

   Working notes for the Typing Latency Tester project, shared between
   the developer and AI agents in the dev container.

   See AGENTS.md for structure and guidelines.
   ```

   **AGENTS.md:**
   ```markdown
   # AGENTS.md

   Working notes for the Typing Latency Tester project — research,
   architecture, reviews, and issue analysis that don't belong in the
   published repository.

   ## Sibling repository

   The main project is expected at `/workspace` (host folder `typing-latency`).
   Read `/workspace/AGENTS.md` and `/workspace/.devcontainer/AGENTS.md` for
   project overview, commit conventions, and development guidelines — they
   apply here too.

   ## This repository

   Mounts at `/workspace-notes` inside the dev container.
   ```

   **CLAUDE.md:**
   ```markdown
   # CLAUDE.md

   Read AGENTS.md in this directory for project context and guidelines.
   ```

3. Tell `docker compose` about the host path. Two equivalent options:

   - Set `TLT_NOTES_DIR` (and optionally `TLT_UTIL_DIR`) in your host
     shell profile (for example, `~/.zshrc`):
     ```bash
     export TLT_NOTES_DIR=/path/to/your/notes-folder
     ```
   - Or write the same values to `.devcontainer/.env` (gitignored;
     auto-loaded by compose):
     ```bash
     cp .devcontainer/.env.example .devcontainer/.env
     # then edit .env and uncomment the two TLT_*_DIR lines
     ```

4. Activate the bind-mount override (also gitignored):
   ```bash
   cp .devcontainer/compose.override.yaml.example \
      .devcontainer/compose.override.yaml
   ```

5. Bring the container down and back up so compose re-reads the mounts:
   ```bash
   ./tlt down && ./tlt up -d
   ```
   The host folder now appears at `/workspace-notes` inside the container.

`./tlt` only stacks the override when either trigger above is in place,
so a clean-room checkout (no `.env`, no shell env) keeps the named-volume
default with no extra steps. See `DEVCONTAINER.md` for the underlying
compose plumbing.

## Documentation in this directory

| File | Describes |
|------|-----------|
| `README.md` | This file — developer orientation |
| `CLAUDE.md` | Dev environment overview for AI agents |
| `DEVCONTAINER.md` | `compose.yaml` / Dockerfile config reference |
| `FIREWALL.md` | Firewall rules, domain allowlist, start up sequence |
| `docs/FIREWALL_HARDENING_WHY.md` | Design rationale vs. Anthropic upstream |
| `OAUTH_LOGIN.md` | Claude Code OAuth login flow and token persistence |
