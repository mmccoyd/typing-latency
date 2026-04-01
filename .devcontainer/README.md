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
| `/workspace-notes` | Docker volume (default) | Working notes — see below for persistent setup |
| `/workspace-util` | Docker volume (default) | Utility tools — see below for persistent setup |
| `/home/dev/.claude` | Named volume | Claude auth and config (persists across rebuilds) |
| `/commandhistory` | Named volume | Shell history (persists across rebuilds) |

VSCode opens `/workspace` by default. To see `/workspace-notes` in the sidebar,
use File > Add Folder to Workspace (or command palette: "Workspaces: Add Folder
to Workspace"). VSCode may prompt to save a `.code-workspace` file.

## Companion notes or utility folder

`/workspace-notes` is for working notes, research, and issue analysis shared
with AI agents during development. By default, it uses a Docker volume —
functional but ephemeral (lost on container removal).
`/workspace-util` is for any utility code not in the repo.

For a persistent setup with its own git history:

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
   the developer and AI agents in the devcontainer.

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

   Mounts at `/workspace-notes` inside the devcontainer.
   ```

   **CLAUDE.md:**
   ```markdown
   # CLAUDE.md

   Read AGENTS.md in this directory for project context and guidelines.
   ```

3. Set `TLT_NOTES_DIR` in your host shell profile (e.g., `~/.zshrc`):
   ```bash
   export TLT_NOTES_DIR=/path/to/your/notes-folder
   ```

4. In `devcontainer.json`, replace the volume mount with the commented-out
   bind mount alternative, then tell git to ignore the local edit:
   ```bash
   git update-index --skip-worktree .devcontainer/devcontainer.json
   ```

5. Rebuild the dev container. The folder appears at `/workspace-notes`.

See `DEVCONTAINER.md` for details on using and undoing git `skip-worktree`
   if you would like git to ignore that change.

## Documentation in this directory

| File | Describes |
|------|-----------|
| `README.md` | This file — developer orientation |
| `CLAUDE.md` | Dev environment overview for AI agents |
| `DEVCONTAINER.md` | `devcontainer.json` settings reference |
| `FIREWALL.md` | Firewall rules, domain allowlist, start up sequence |
| `docs/FIREWALL_HARDENING_WHY.md` | Design rationale vs. Anthropic upstream |
| `OAUTH_LOGIN.md` | Claude Code OAuth login flow and token persistence |
