# Container development environment

Claude Code sandbox for C++ and Python development of the Typing Latency Tester.

> [!CAUTION]
> This Docker Compose development environment is
> only best suited for use on a dedicated development host as described below.
> Running this container on a machine with other data you care
> about carries extra risks.
> This caution is about this Docker container, not the project as a whole.
> Nor is it about editing or building the project files in VS Code on the host,
> without running an AI agent.
> The container may evolve to be more broadly useful in the future.

The container is designed for use on a dedicated host behind
an isolating git server, our development setup.
The in-container workflow is through Neovim and Claude Code.
In our setup, code changes go through:

-   Container
    -   Credentials: Anthropic only
-   Host
    -   Dedicated to this project
    -   Credentials: local git server for restricted git shell only
    -   Linux
-   Git server cutout
    -   Physical machine on local network
    -   Credentials: none
    -   Git behind ssh
    -   Alpine Linux
-   Review laptop
    -   No open ports
    -   Credentials: local git server and GitHub
    -   macOS
-   GitHub

Our workflow separately uses VS Code on the host with PlatformIO
for the more direct microcontroller-attached aspects of creating
and testing the firmware.
But the VS Code extensions aren't installed into the container,
and VS Code won't be able to open the container as is.

PlatformIO can be loaded into the container for running native architecture
test cases and for building the microcontroller firmware.

## Container security

The container runs under rootful Docker CE on the host.
The AI agent (Claude Code) runs as an unprivileged user
(`dev`, `uid` 1000, matched to the host user)
and the only `sudo`-allowed entry is for `init-firewall.sh`.
At entry (PID 1 as `dev`), the container uses `init-firewall.sh`
to set the in-container nftables egress allowlist.
After that, no processes run as root in normal operation.
Linux capabilities begin with `cap_drop: ALL`
and add only what's needed for the init:
NET_ADMIN, NET_RAW, SETUID, SETGID, AUDIT_WRITE, and DAC_OVERRIDE.
For the details, see `docker/compose.yaml`.
Dropping all first prevents future Docker default-set
additions from leaking in.

Containment comes from four layers, not from the container alone:

1)  Capability minimization and running unprivileged by default.
2)  Read-only bind mounts over the agent's own control surfaces
    (`.claude/`, `docker/hooks/`)
    plus tool use Edit/Write blocks within `/home/dev/.claude/`
    to respectively prevent or limit the container's ability to
    rewrite what governs it.
3)  In-container nftables egress allowlist,
    which restricts outbound traffic to the Anthropic API,
    a small set of package mirrors, and GitHub
    (though GitHub is a huge surface).
4)  A downstream review chain. The container commits only to
    the bind-mounted workspace; push to the local git
    server happens from the host; and a final human review on a
    separate laptop precedes any push to GitHub.

Rootful was chosen over rootless or `userns-remap` for transparency
of host-side editing, particularly of the container and AI files
as those evolve.
With the container `dev` and the host user sharing one UID,
bind-mounted source files are accessible from either side without
`idmap`, `chown`, or ACL workarounds.
The cost is that container root equals host root.
That may be reasonable here as the agent never runs
as root and the `cap_drop` list precludes most paths to it.
But a stricter option using Podman rootless with host-side egress
filtering is a likely future evolution.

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

Two paths under `/workspace` are re-mounted read-only on top of the bind —
`.claude/` and `docker/hooks/` — so the container can't rewrite what
governs it. See [Container security](#container-security) above.

The container runs through `docker compose`, entered from a host
terminal via the `./tlt` wrapper at the repo root (`./tlt up -d`,
`./tlt exec dev zsh`). The host editor — VSCode, Neovim, or
otherwise — opens the project folder directly, with no server
inside the container. See `dev_docs/container_use.md` for the full
daily flow.

## Companion notes or utility folder

`/workspace-notes` and `/workspace-util` default to ephemeral
`tlt-notes` and `tlt-util` named volumes. To back either with a
persistent host folder — its own git history, editable from the
host — see `docs/notes_folder_setup.md`.

## Documentation in this directory

| File | Describes |
|------|-----------|
| `README.md` | This file — developer orientation |
| `CLAUDE.md` | Dev environment overview for AI agents |
| `docs/container_config_setup.md` | `compose.yaml` / Dockerfile config reference |
| `FIREWALL.md` | Firewall rules, domain allowlist, startup sequence |
| `docs/FIREWALL_HARDENING_WHY.md` | Design rationale vs. Anthropic upstream |
| `docs/companion_mounts_perms.md` | Companion mount ownership (uid) and the chown fallback |
| `docs/notes_folder_setup.md` | Host-folder setup for the companion notes/util mounts |
| `OAUTH_LOGIN.md` | Claude Code OAuth login flow and token persistence |
