# Dev container `.json` notes

JSON doesn't allow comments, so this file documents the non-obvious settings.

## Build arguments

Only `TZ` is passed as a build argument — it's host-dependent (`${localEnv:TZ}`, defaulting
to `America/Los_Angeles`). Tool versions (`GIT_VERSION`, `GIT_DELTA_VERSION`,
`VALE_VERSION`, `HARPER_VERSION`, `LTEX_LS_PLUS_VERSION`, `UV_VERSION`,
`GOOGLETEST_VERSION`) are static constants pinned directly in the Dockerfile
`ARG` declarations, which is the source of truth for them.

## Build context

`"context": ".."` sets the build context to the repo root (not `.devcontainer/`).
This is required so the Dockerfile can `COPY` files from `.devcontainer/scripts/`,
`.devcontainer/home_skel/`, and project root (`pyproject.toml`, `uv.lock`).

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

## `remoteEnv`

Git author/committer identity is forwarded from the host environment via
`GIT_AUTHOR_NAME` and `GIT_AUTHOR_EMAIL`. Set these on your host before opening
the dev container.

## Companion mount ownership

`/workspace-notes` and `/workspace-util` are pre-created in the image
owned by `dev:dev`,
so a fresh named volume inherits that ownership on first mount
and a bind mount works whenever the host directory's uid is 1000
(the common case on Linux).
No runtime root chown is needed.
For the rare uid-mismatch case,
see `docs/COMPANION_MOUNTS_PERMS.md`.

## Life cycle commands

- `postCreateCommand` — runs once when the container is first created.
  `scripts/post-create.sh` runs three steps in order:
  `git config core.hooksPath .githooks` wires up the repo's git hooks,
  `scripts/install-claude-hooks.sh` deploys the commit-subject hook from
  `hooks/` into `~/.claude/hooks/` and registers it in Claude Code's settings,
  and `vale sync` downloads the prose-linter style packages configured in `.vale.ini`.
- `postStartCommand` — runs on every container start:
  `sudo /usr/local/bin/init-firewall.sh` rebuilds the nftables allowlist (see `FIREWALL.md`).
- `waitFor: postStartCommand` — VS Code waits for the firewall to be up before
  marking the container ready.

## Claude Code hooks

Claude Code reads hooks from two layers,
both active in this container:

-   **Project-committed:** `/workspace/.claude/settings.json`
    is checked into the repo and applies to any agent
    working in this project.
    It currently registers a `PostToolUse` hook on
    `Edit | Write | MultiEdit`
    that runs `.devcontainer/hooks/lint-on-edit.sh` —
    a dispatching wrapper that runs `shfmt` plus `shellcheck`
    on `*.sh` files and `hadolint` on `Dockerfile*` files,
    surfacing findings back to the model on exit code 2.
    Pairs with the git `pre-commit` hook at `.githooks/pre-commit`,
    which runs the same checks against the matching staged files.

-   **Per-user, installed at container create:**
    `scripts/install-claude-hooks.sh` merges a `PreToolUse`
    `commit-subject` hook into `~/.claude/settings.json`.
    Per-user because the target file lives in the
    `claude-code-config-*` named volume,
    not the workspace.
    The hook script lives at `.devcontainer/hooks/check-commit-subject.sh`.

The split is deliberate:
project-committed for things every agent in this repo should run
(shell lint),
per-user for behavior that lives with the dev's Claude Code config
(commit-subject prompts).
