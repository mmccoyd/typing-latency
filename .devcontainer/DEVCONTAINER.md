# Dev container config notes

This file documents the non-obvious settings in `compose.yaml`,
its companion `compose.override.yaml.example`, and the
`Dockerfile`.

## Build arguments

Only `TZ` is passed as a build argument — it's host-dependent.
`compose.yaml` reads it from the calling shell with a fallback
(`${TZ:-America/Los_Angeles}`). All other tool versions are
static constants in the `ARG` block at the top of the
`Dockerfile`, which is the source of truth.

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

Tools fetched from GitHub releases are verified at download against per-arch
`<TOOL>_SHA256_AMD64/_ARM64` pins by `scripts/fetch-verified.sh`,
so a force-moved tag or tampered asset fails the build.
Bumping one means changing its `_VERSION` and refreshing both hashes —
from the tool's published checksums file where one exists (lazygit, vale),
otherwise by hashing the downloaded asset.
`pikchr` and `googletest` aren't GitHub-release binaries and carry their own
integrity pins, noted below.

| ARG | Notes |
|-----|-------|
| `LAZYGIT_VERSION` | Terminal Git UI; tarball from GitHub releases. |
| `GIT_DELTA_VERSION` | `.deb` from GitHub releases. |
| `PIKCHR_VERSION` | Human-readable label; the actual integrity pin is the COMMIT SHA plus per-source-file SHA256 in `install-pikchr.sh`. |
| `VALE_VERSION`, `HARPER_VERSION`, `LTEX_LS_PLUS_VERSION` | Prose linters from GitHub releases. |
| `GOOGLETEST_VERSION` | C++ unit-test framework, vendored at build time via PlatformIO. |
| `TREE_SITTER_VERSION`, `NVIM_VERSION` | Editor support. |
| `SHFMT_VERSION`, `HADOLINT_VERSION` | Shell and Dockerfile linters. |

## Build context

`"context": ".."` sets the build context to the repo root (not `.devcontainer/`).
This is required so the Dockerfile can `COPY` files from `.devcontainer/scripts/`,
`.devcontainer/home_skel/`, and project root (`pyproject.toml`, `uv.lock`).

## Capabilities and resource limits

`compose.yaml` drops the full Docker default capability set
(`cap_drop: [ALL]`) and re-adds only what's required, so a
future Docker release that widens the default doesn't silently
grant new capabilities to this container.

| Capability | Why |
|------------|-----|
| `NET_ADMIN` | `init-firewall.sh` programs `nftables` at container start. |
| `NET_RAW` | Raw sockets for ad-hoc `dig`/`ping` debugging; `nft` itself only needs `NET_ADMIN`. |
| `SETUID`, `SETGID` | `sudo init-firewall.sh` switches uid via `setresuid`/`setresgid`. |
| `AUDIT_WRITE` | sudo logs to the kernel audit subsystem; absent, it warns on every invocation. |
| `DAC_OVERRIDE` | Defensive — sudo's PAM stack occasionally reads files outside the strict DAC path. |

`pids_limit: 2048` caps process count so a runaway loop or fork
bomb can't exhaust the host's pid namespace. Steady-state count
is a few dozen, so 2048 leaves headroom for parallel builds and
the agent's subprocess fan-out.

## Named volumes

Four named volumes persist across container rebuilds:

| Volume | Mount | Purpose |
|--------|-------|---------|
| `tlt-commandhistory` | `/commandhistory` | zsh history |
| `tlt-claude-config` | `/home/dev/.claude` | Claude auth token and config |
| `tlt-notes` | `/workspace-notes` | Working notes (default; swap to host bind via override — see `README.md`) |
| `tlt-util` | `/workspace-util` | Utility code (default; swap to host bind via override — see `README.md`) |

Volume names are stable — no per-build suffix — so volumes
survive `compose down && up` and image rebuilds. Removing one
requires an explicit `docker volume rm`. See `OAUTH_LOGIN.md`
for what removing `tlt-claude-config` means for
re-authentication.

## Read-only agent-control mounts

Two narrower bind mounts stack on top of the `/workspace` bind
with `read_only: true`, keeping the running agent from
modifying the files that govern its own behavior:

| Mount | Covers |
|-------|--------|
| `/workspace/.claude` | settings, permission denylist, slash commands, agent `CLAUDE.md` |
| `/workspace/.devcontainer/hooks` | scripts wired into Claude `PreToolUse` / `PostToolUse` and git's commit-msg |

Read-only applies only at the container's mount point. Host
edits work as before. Inside the container, writes fail with
`EROFS` regardless of path or tooling — the boundary is a
filesystem property, not a pattern-match on command strings.

The `/workspace/.claude` mount has no functional cost: Claude
Code's runtime-writable state (OAuth token, todos, project
memory) lives at `CLAUDE_CONFIG_DIR=/home/dev/.claude`, the
`tlt-claude-config` named volume above.

`.devcontainer/hooks/` is scoped narrowly on purpose. Mounting
all of `.devcontainer/` read-only would block in-container
pre-commit formatters (`shfmt` on `scripts/*.sh`, for example)
from rewriting their targets. Revisit if the pre-commit set
is ever audited and confirmed to leave `.devcontainer/` alone.

## Companion notes — persistent setup

`/workspace-notes` and `/workspace-util` default to the
`tlt-notes` and `tlt-util` named volumes declared in
`compose.yaml`. To bind them to host folders instead, create
`.devcontainer/compose.override.yaml` (from the committed
`.example` template) and supply the host paths via
`TLT_NOTES_DIR` / `TLT_UTIL_DIR` — either exported in your
shell or written into `.devcontainer/.env` (also from the
`.example` template).

Both instantiated files are gitignored, so there's no
`skip-worktree` dance. The `./tlt` wrapper picks up the
override automatically when either trigger is in place. See
`README.md` in this directory for the full step-by-step.

## Container environment

The `environment:` block in `compose.yaml` sets the
container-side defaults:

- `CLAUDE_CONFIG_DIR=/home/dev/.claude` — tells Claude Code
  where its config lives (the named volume).
- `DISABLE_AUTOUPDATER=1` — prevents Claude Code from
  auto-updating inside the container. Rebuild the image to
  pick up new versions instead.
- `ENABLE_PROMPT_CACHING_1H=1` — opts into Claude Code's
  1-hour prompt cache TTL.

## Host environment passthrough

`compose.yaml` forwards git author/committer identity from the
host shell using `${GIT_AUTHOR_NAME:-}` / `${GIT_AUTHOR_EMAIL:-}`
interpolation (with empty defaults so a host that hasn't set
them doesn't break `compose up`). Export these in your host
profile before running `./tlt up -d` if you want in-container
commits to carry your identity.

## Companion mount ownership

`/workspace-notes` and `/workspace-util` are pre-created in the image
owned by `dev:dev`,
so a fresh named volume inherits that ownership on first mount
and a bind mount works whenever the host directory's uid is 1000
(the common case on Linux).
No runtime root chown is needed.
For the rare uid-mismatch case,
see `docs/COMPANION_MOUNTS_PERMS.md`.

## Lifecycle

`compose.yaml` sets the container's `command:` to
`scripts/entrypoint.sh`, which runs three phases in order:

- **Every start:** `sudo /usr/local/bin/init-firewall.sh`
  rebuilds the nftables allowlist (see `FIREWALL.md`). Fatal
  on failure — the firewall's ERR trap leaves a deny-all
  ruleset before exiting non-zero, so "firewall broken"
  never means "firewall absent."
- **Once per container instance:** `scripts/post-create.sh`,
  gated by sentinel `/home/dev/.post-create-done` in the
  image-writable layer (so `compose restart` skips it but
  `compose down && up` re-runs). It does four things in order:
  `git config core.hooksPath .githooks` wires the repo's git
  hooks, `scripts/install-claude-hooks.sh` deploys the
  commit-subject hook from `hooks/` into `~/.claude/hooks/`
  and registers it in Claude Code's settings, `vale sync`
  downloads the prose-linter style packages configured in
  `.vale.ini`, and `uv sync --frozen` builds `/workspace/.venv`
  from `uv.lock` so the Ruff and Python tooling find the
  interpreter on first activation (cache pre-warmed at
  image-build time, so this runs offline).
- **Then idle:** `exec sleep infinity` keeps the container
  alive so `./tlt exec dev zsh` can attach.

Post-create failures log to stderr (visible in `./tlt logs`)
and append a line to `/run/container-degraded`; the zsh login
banner reads it on every `./tlt exec dev zsh`. The sentinel
stays absent so the next start retries — the container never
crashes on post-create failure.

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
    `tlt-claude-config` named volume,
    not the workspace.
    The hook script lives at `.devcontainer/hooks/check-commit-subject.sh`.

The split is deliberate:
project-committed for things every agent in this repo should run
(shell lint),
per-user for behavior that lives with the dev's Claude Code config
(commit-subject prompts).
