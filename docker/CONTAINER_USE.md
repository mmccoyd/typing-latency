# Container use

**Scope:** how the project's development container relates to the host,
what runs where, and how to start and use the container day to day.

## Goals

Development can be host or container based:

-   Host based with no AI, for simpler tasks or more
    traditionally, assuming VSCode or Neovim.
-   Container based with AI assist with limited
    host connection beyond filesystem sharing,
    and explicitly no container to VSCode connection for security
    reasons.

The development container is the sandbox for the AI-assisted development.
The repository is bind-mounted in, Claude Code runs inside, and the
agent's scope is constrained by Linux capabilities and the firewall.

Two design choices follow from that:

-   A host editor opens the repository as a plain folder
    on the host filesystem. It doesn't reach into
    the container and doesn't run a server inside it.
    VSCode and Neovim are the anticipated host editors.
-   The container has Claude Code itself and a copy of the project
    toolchain (clang, uv, pytest, and so on). 
    Neovim is the anticipated in-container editor,
    often with minimal config for light checks or edits,
    but able to load a full config via a manual symlink to the utility mount.

Removing the editor↔container bridge narrows the host↔container
channels to two: file contents through the bind mounts, and a TTY
through `docker exec` when entering the container. VSCode extension RPC,
language server traffic, and file watcher events no longer cross.
Terminal IO crosses, as the docker exec TTY, but through a narrow,
well-understood docker channel rather than the wide bridge a VSCode
server provides.
This way the bounds of the container are more clearly defined.

## Architecture sketch

```
Host                                  Container
─────────────────────────────         ─────────────────────────────
VS Code ─┐                             ┌─ Claude Code (AI agent)
Neovim  ─┼── edit files on host        ├─ Neovim (in-container)
git     ─┘                             ├─ uv, clang, pytest, ...
                                       └─ nftables firewall (egress)
       │                                           │
       └─ bind mounts /workspace[, -notes, -util] ─┘
              (only host↔container channels)
```

Additional mounts inside the container:

-   `/workspace-notes` — working notes shared with the AI, either
    a host bind (`TLT_NOTES_DIR`) or a named volume.
-   `/workspace-util` — ad-hoc utility mount, same pattern.
-   `/home/dev/.claude` — named volume holding Claude Code's
    OAuth state and config; survives rebuilds.
-   `/commandhistory` — named volume for shell history.

## Basic container use workflow

Build: One-time (run on the host):

```bash
# Build: Create the container.
./tlt build
```

Daily: start and entry (run on the host):

```bash
# Up: Start the container detached, with firewall up.
./tlt up -d

# Exec: Enter the container.
./tlt exec dev zsh
```

The container is long-running by design, so multiple desktop
entry points share one warm environment without paying repeated
startup costs.

To bring the container down:

```bash
# Down: Bring the container down.
./tlt down
```

`./tlt` is a host-side wrapper around `docker compose` that
supplies the `-f docker/compose.yaml` path automatically
and stacks `compose.override.yaml` for bind-mounting
`/workspace-notes` and `/workspace-util` to host paths. The
override loads when either `TLT_NOTES_DIR` and `TLT_UTIL_DIR`
are exported in the calling shell, or `docker/.env`
exists. Without either trigger, the named-volume defaults from
`compose.yaml` apply, which is useful for clean-config runs.

See `docker/.env.example` and
`docker/compose.override.yaml.example` for the templates;
both instantiated files are gitignored.

Plain `docker compose -f docker/compose.yaml ...` works
too if you'd rather not use the wrapper.

On the host, editors open the repository folder directly:

```bash
code  /path/to/typing-latency
nvim  /path/to/typing-latency
```

There is no `devcontainer.json` file so that
VSCode's Dev Containers extension will no longer offer "Reopen in
Container." If a future VSCode or extension change makes the
prompt appear anyway, **decline it** — launching a VSCode
server inside the container reintroduces the bridge this setup
was built to remove.

## What lives where

| What           | Host                            | Container                          |
|----------------|---------------------------------|------------------------------------|
| Git repository | Local repository (source truth) | Same repository (via bind mount)   |
| Git binary     | Host version                    | Container version (to match host)  |
| Editor: VSCode | + extensions                    | —                                  |
| Editor: Neovim | + packages + LSPs               | Config: bare or via bind mount     |
| AI             | —                               | Claude Code (AI agent)             |
| Toolchain      | Host toolset                    | Pinned project toolchain           |
| Host only      | Browser, GUI clients            | —                                  |

The git repository history holds the results of the development work.
It is accessed and changed by the other tools, both on-host and in-container.
The `.git/` directory lives in the workspace bind mount, so host git
and container git operate on the same repository state.
The container's git binary is built from the host's pinned source
to avoid index-format divergence on the shared `.git/`.
Splitting the git stacks (separate state per side) is a future goal,
not the current shape.

Host editor LSPs (clangd, Python language servers, Vale, and so
on) read host-installed tools. They don't see the container's
pinned versions. Treat the two surfaces as independent. The
container's toolchain is the one that backs tests, lints, and
CI parity.

## Worktrees

Multi-agent git worktrees live at `/workspace/.worktrees/<branch>/`
under the bound mount, so a single container sees every worktree.
Each agent shell `cd`s into its worktree. No per-worktree
container is needed.

## Firewall startup

`init-firewall.sh` runs from the container's startup sequence
before any other process inside the container. It denies egress
except to the project allowlist. See `docker/FIREWALL.md`
for the allowlist and rationale.
