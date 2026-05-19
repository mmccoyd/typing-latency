# Container use

**Scope:** how the project's dev container relates to the host,
what runs where, and how to start and use the container day to
day.

## Goals

The development setups are supported:

-   Host based development with no AI, for simpler tasks,
    with VSCode or Neovim.
-   Container based AI assisted development with limited
    host connection beyond filesystem sharing,
    and explicitly no container to VSCode connection for security
    reasons.

The dev container is the sandbox for the AI-assisted development. The
repository is bind-mounted in, Claude Code runs inside, and the
firewall plus capability limits the scope of what the agent can do.

Two design choices follow from that:

-   The host editor (VSCode or Neovim) opens the repository as a
    plain folder on the host filesystem. It doesn't reach into
    the container and doesn't run a server inside it.
-   The container has Claude Code itself and a copy of the project
    toolchain (clang, uv, pytest, and so on). Editing inside the
    container uses Neovim (or vim etc.), kept intentionally light per
    the project's nvim split policy.

Removing the editor↔container bridge narrows the host↔container
channels to two: file contents through the bind mount, and a TTY
through `docker exec` when entering the container. Extension RPC,
language server traffic, and file watcher events no longer cross.
Terminal IO does cross — that's the docker exec TTY, the
deliberate entry point — but through a narrow, well-understood
docker channel rather than the wide multiplexed bridge a VSCode
server provides. The container becomes auditable in a way it
isn't when a VSCode server runs inside it.

## Architecture sketch

```
Host                                  Container
─────────────────────────────         ─────────────────────────────
VS Code ─┐                             ┌─ Claude Code (AI agent)
Neovim  ─┼── edits files on host       ├─ Neovim (in-container)
git     ─┘                             ├─ uv, clang, pytest, ...
                                       └─ nftables firewall (egress)
        │                                          │
        └────────── bind mount /workspace ─────────┘
                  (only host↔container channel)
```

Additional mounts inside the container:

-   `/workspace-notes` — working notes shared with the AI, either
    a host bind (`TLT_NOTES_DIR`) or a named volume.
-   `/workspace-util` — ad-hoc utility mount, same pattern.
-   `/home/dev/.claude` — named volume holding Claude Code's
    OAuth state and config; survives rebuilds.
-   `/commandhistory` — named volume for shell history.

## Basic use workflow

One-time build (run on the host):

```bash
# Build: Create the container.
./tlt build
```

Daily start and entry (run on the host):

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
supplies the `-f .devcontainer/compose.yaml` path automatically
and stacks `compose.override.yaml` for bind-mounting
`/workspace-notes` and `/workspace-util` to host paths. The
override loads when either `TLT_NOTES_DIR` and `TLT_UTIL_DIR`
are exported in the calling shell, or `.devcontainer/.env`
exists. Without either trigger, the named-volume defaults from
`compose.yaml` apply — useful for clean-room runs.

See `.devcontainer/.env.example` and
`.devcontainer/compose.override.yaml.example` for the templates;
both instantiated files are gitignored.

Plain `docker compose -f .devcontainer/compose.yaml ...` works
too if you'd rather not use the wrapper.

On the host, the editor opens the repository folder directly:

```bash
code  /path/to/typing_latency_tester
nvim  /path/to/typing_latency_tester
```

The `.devcontainer/devcontainer.json` file has been removed so
VSCode's Dev Containers extension no longer offers "Reopen in
Container." If a future VSCode or extension change makes the
prompt appear anyway, **decline it** — launching a VSCode
server inside the container reintroduces the bridge this setup
was built to remove.

## Worktrees

Multi-agent git worktrees live at `/workspace/.worktrees/<branch>/`
under the bound mount, so a single container sees every worktree.
Each agent shell `cd`s into its worktree. No per-worktree
container is needed.

## What lives where

| Host                            | Container                          |
|---------------------------------|------------------------------------|
| Repository files (source truth) | Pinned project toolchain           |
| VSCode + extensions             | Claude Code (AI agent)             |
| Host nvim and LSPs              | neovim (light-duty editing)        |
| Host git, gh                    | uv venv, pytest, mypy, ty, ruff    |
| Browser, GUI clients            | Container git (built from source)  |

Host editor LSPs (clangd, Python language servers, Vale, and so
on) read host-installed tools. They don't see the container's
pinned versions. Treat the two surfaces as independent. The
container's toolchain is the one that backs tests, lints, and
CI parity.

Git is a current exception to the host/container split. The
`.git/` directory lives in the workspace bind mount, so host git
and container git operate on the same repository state. The
container's git binary is built from the host's pinned source to
avoid index-format divergence on the shared `.git/`. Splitting
the git stacks (separate state per side) is a future goal, not
the current shape.

## Firewall startup

`init-firewall.sh` runs from the container's startup sequence
before any other process inside the container. It denies egress
except to the project allowlist. See `.devcontainer/FIREWALL.md`
for the allowlist and rationale.
