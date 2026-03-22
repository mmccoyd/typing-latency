# Dev container `.json` notes

JSON doesn't allow comments, so this file documents the non-obvious settings.

## Build arguments

Only `TZ` is passed as a build arg — it is host-dependent (`${localEnv:TZ}`, defaulting
to `America/Los_Angeles`). Tool versions (`GIT_DELTA_VERSION`, `ZSH_IN_DOCKER_VERSION`,
`GOOGLETEST_VERSION`) are static constants pinned directly in the Dockerfile `ARG`
declarations, which is the source of truth for them.

## Build context

`"context": ".."` sets the build context to the repo root (not `.devcontainer/`).
This is required so the Dockerfile can `COPY` files like `pyproject.toml` and `uv.lock`
that live outside `.devcontainer/`.

## `runArgs`

`NET_ADMIN` and `NET_RAW` capabilities are required by `init-firewall.sh` to configure
`nftables` at container startup.

## Named volumes

Three named volumes persist across container rebuilds:

| Volume | Mount | Purpose |
|--------|-------|---------|
| `claude-code-shellhistory-*` | `/commandhistory` | zsh history |
| `claude-code-config-*` | `/home/dev/.claude` | Claude auth token and config |
| `workspace-notes-*` | `/workspace-notes` | Working notes (default, ephemeral) |
| `workspace-util-*` | `/workspace-util` | Utility code (default, ephemeral) |

The `*` is the `devcontainerId` — a stable identifier per dev container instance.
A new dev container (different machine, explicit removal) gets a new ID and empty volumes.
See `OAUTH_LOGIN.md` for what that means for reauthentication.

## Companion notes — persistent setup

The `/workspace-notes` and `/workspace-util` default to Docker volumes
(ephemeral — lost on container removal).
To use a persistent host folder instead, replace the volume mount in
`devcontainer.json` with the commented-out bind mount alternative, setting
`TLT_NOTES_DIR` or `TLT_UTIL_DIR` to the host path. 

Then, if you would like git to ignore that change as a local edit,
use `skip-worktree`:

```bash
git update-index --skip-worktree .devcontainer/devcontainer.json
```

To undo (before committing changes to `devcontainer.json`):

```bash
git update-index --no-skip-worktree .devcontainer/devcontainer.json
```

See `README.md` in this directory for the full note folder setup.

## `containerEnv`

- `CLAUDE_CONFIG_DIR` — tells Claude Code where its config lives (the mounted volume).
- `DISABLE_AUTOUPDATER=1` — prevents Claude Code from auto-updating inside the container.
  Rebuild the image to pick up new versions instead.
- `POWERLEVEL9K_DISABLE_GITSTATUS=true` — disables the git status segment in the
  Powerlevel10k prompt, which is slow inside a bind-mounted workspace.

## `remoteEnv`

Git author/committer identity is forwarded from the host environment via
`GIT_AUTHOR_NAME` and `GIT_AUTHOR_EMAIL`. Set these on your host before opening
the dev container.

## Life cycle commands

- `postCreateCommand` — runs once when the container is first created:
  `git config core.hooksPath .githooks` wires up the repo's git hooks, and
  `install-claude-hooks.sh` installs the PreToolUse commit-subject hook into
  Claude Code's settings.
- `postStartCommand` — runs on every container start:
  `sudo /usr/local/bin/init-firewall.sh` rebuilds the iptables allowlist (see `FIREWALL.md`).
- `waitFor: postStartCommand` — VS Code waits for the firewall to be up before
  marking the container ready.
