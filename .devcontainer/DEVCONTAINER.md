# Dev container `.json` notes

JSON doesn't allow comments, so this file documents the non-obvious settings.

## Build context

`"context": ".."` sets the build context to the repo root (not `.devcontainer/`).
This is required so the Dockerfile can `COPY` files like `pyproject.toml` and `uv.lock`
that live outside `.devcontainer/`.

## `runArgs`

`NET_ADMIN` and `NET_RAW` capabilities are required by `init-firewall.sh` to configure
`nftables` at container startup.

## Volumes

Two named volumes persist across container rebuilds:

| Volume | Mount | Purpose |
|--------|-------|---------|
| `claude-code-shellhistory-*` | `/commandhistory` | zsh history |
| `claude-code-config-*` | `/home/dev/.claude` | Claude auth token and config |

The `*` is the `devcontainerId` — a stable identifier per dev container instance.
A new dev container (different machine, explicit removal) gets a new ID and empty volumes.
See `OAUTH_LOGIN.md` for what that means for reauthentication.

## containerEnv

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
  `git config core.hooksPath .githooks` wires up the repo's git hooks.
- `postStartCommand` — runs on every container start:
  `sudo init-firewall.sh` rebuilds the iptables allowlist (see `FIREWALL.md`).
- `waitFor: postStartCommand` — VS Code waits for the firewall to be up before
  marking the container ready.
