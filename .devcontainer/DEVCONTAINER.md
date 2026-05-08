# Dev container `.json` notes

JSON doesn't allow comments, so this file documents the non-obvious settings.

## Build arguments

Only `TZ` is passed as a build argument — it's host-dependent
(`${localEnv:TZ}`, defaulting to `America/Los_Angeles`).
All other tool versions are static constants in the `ARG` block
at the top of the `Dockerfile`, which is the source of truth.

### Tool versions and why

The pin set is a mix of host-parity pins
(where a mismatch with the host caused real friction)
and reproducibility pins (frozen for deterministic rebuilds).
See `CLAUDE.md` for the broader stance.

Host-parity pins:

| ARG | Reason |
|-----|--------|
| `LLVM_VERSION` | Match the host VS Code's bundled clangd. Trixie's default LLVM 19 lags. |
| `GIT_VERSION` (with `GIT_COMMIT` and `GIT_TARBALL_SHA256`) | Avoid 2.47-vs-2.51 bind-mount index divergence; pinned by content hash, not tag. |
| `UV_VERSION` | uv bootstraps Python 3.14, the project's intentional Python pin. |

Reproducibility pins (bump in lockstep when the upstream is upgraded):

| ARG | Notes |
|-----|-------|
| `GIT_DELTA_VERSION` | Single binary from GitHub releases. |
| `PIKCHR_VERSION` | Human-readable label; the actual integrity pin is the COMMIT SHA plus per-source-file SHA256 in `install-pikchr.sh`. |
| `VALE_VERSION`, `HARPER_VERSION`, `LTEX_LS_PLUS_VERSION` | Prose linters from GitHub releases. |
| `GOOGLETEST_VERSION` | C++ unit-test framework, vendored at build time. |
| `TREE_SITTER_VERSION`, `NVIM_VERSION` | Editor support. |
| `SHFMT_VERSION`, `HADOLINT_VERSION` (with per-arch `HADOLINT_SHA256_*`) | Shell and Dockerfile linters; hadolint pins per-arch SHA256s in the same `ARG` block. |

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
  `scripts/post-create.sh` runs four steps in order:
  `git config core.hooksPath .githooks` wires up the repo's git hooks,
  `scripts/install-claude-hooks.sh` deploys the commit-subject hook from
  `hooks/` into `~/.claude/hooks/` and registers it in Claude Code's settings,
  `vale sync` downloads the prose-linter style packages configured in `.vale.ini`,
  and `uv sync --frozen` builds `/workspace/.venv` from `uv.lock` so the Ruff
  and Python extensions find the interpreter on first activation (cache
  pre-warmed at image-build time, so this runs offline).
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
