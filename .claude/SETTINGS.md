# Claude Code permissions

This file documents the auto-approve rules in `.claude/settings.json`.
Strict JSON disallows comments, so the rationale lives here instead.
Blank lines in the `allow` array group related rules visually,
and this file uses the same grouping.

## Rule grammar

The `Bash(prefix *)` form auto-approves any command matching that
prefix, with a word boundary on the trailing space. The legacy
`Bash(prefix:*)` form is equivalent. Compound commands (`;`, `&&`,
`||`, `|`, and similar) are split and matched per segment, so a
rule on `git log` doesn't cover `git log; rm -rf /`.

Splitting stops at operators, though: the matcher doesn't evaluate
command substitution or variable expansion inside an argument.
A `$(…)` or backtick substitution is part of the argument string,
so it matches the trailing glob as literal text and then runs when
Bash executes the line. `head $(rm -rf /)` matches `Bash(head *)`,
and the inner `rm -rf /` fires anyway. So a globbed rule trusts the
command name, not its arguments: it bounds what runs first, never
what a substitution smuggles in.

## Framing

-   "Locked co-dev tool," not "approved"/"pre-approved" (those imply auto-approve).
-   Ask-only by design; the win is fatigue reduction, not auto-approval.

For overloaded commands where the same name reads or writes
depending on args (`git branch`, `git tag`, etc.),
only specific read-only forms are listed.

Path arguments use `//` for system-absolute (for example,
`//tmp/commit-msg-draft`) and a single `/` for project-relative.
This is Claude Code's grammar, not a typo.

## Allow

### Tool version probes

-   `claude --version`, `clangd --version`, `harper-ls --version`,
    `ltex-ls-plus --version` — sanity checks for the dev toolchain.
    Pure read.

### Read-only `git`: Generic prefixes

These commands are read-only regardless of args, so the trailing
glob is safe.

-   `git blame *`, `git diff *`, `git log *`, `git show *`,
    `git status *` — the staples.
-   `git rev-parse *`, `git describe *`, `git merge-base *` —
    ref resolution.
-   `git ls-files *`, `git ls-tree *`, `git cat-file *`,
    `git for-each-ref *`, `git shortlog *`,
    `git grep *` — tree and history inspection.

### Read-only `git`: Overloaded commands

These commands write when given creation or deletion args, so
only the listed forms auto-approve.

-   `git branch`, `git branch -v`, `git branch -vv`,
    `git branch -a`, `git branch --list *` — list-only forms.
    `git branch -d/-D/-m` still prompts.
-   `git tag`, `git tag -l *`, `git tag --list *` — list-only.
    Creating or deleting tags still prompts.
-   `git reflog`, `git reflog show *`, `git reflog exists *` —
    list and existence checks. `git reflog delete/expire`
    still prompts.
-   `git remote -v`, `git remote get-url *` — listing only.
    `git remote add/remove/set-url` still prompts.
-   `git symbolic-ref --short *` — read-only via the `--short`
    form. `git symbolic-ref HEAD <ref>` (setting HEAD) still
    prompts.
-   `git config --get *`, `git config --get-all *`,
    `git config --list`, `git config -l` — read-only.
    Setting values still prompts.
-   `git worktree list`, `git worktree list *` — listing only.
    `git worktree add/remove` still prompts.

### Deliberately excluded

`git fetch --dry-run` is read-only, but plain `git fetch` mutates
remote-tracking refs, and there's no clean glob that matches only
`--dry-run`. Approve fetches case by case.

`git stash list` is read-only, but stash is shared across worktrees
in this repo and avoidance is the project convention. Don't
auto-approve it; the easier the read, the easier the accidental
write.

`head`, `tail`, and `cut` were deliberately left off this list.
File reads go through the `Read` tool, which lands content in
context but can't pipe or redirect it onward the way a Bash command
can. Routing reads through `Read` also keeps the prompt on
out-of-workspace paths, which an allowlisted `head *` would have
skipped.

### System inspection

-   `dpkg -l` — list installed Debian packages. Pure read.

### Prose linting

-   `vale *` — the Vale prose linter, called after any `.md` edit.
    Vale doesn't write files, only emits diagnostics.

### Shell and Dockerfile linting

-   `shfmt *` — shell formatter. Covers both `-d` (diff/check) and
    `-w` (writes the file). Write mode is a deterministic transform
    against the project's pinned flags (`-i 4 -ci -sr`), and the
    lint hooks catch any divergence, so the trust posture matches
    auto-running clang-format.
-   `shellcheck *` — shell static analyzer. Pure read, emits
    diagnostics only.
-   `hadolint *` — Dockerfile linter. Pure read, emits diagnostics.
    Reads project suppressions from `.hadolint.yaml` at repo root.

### Commit message scratch file

The `/commit` skill writes a draft to `/tmp/commit-msg-draft`,
validates it, and presents it for approval.

-   `Read(//tmp/commit-msg-draft)`, `Edit(//tmp/commit-msg-draft)`
    — the draft file itself.
-   `gitlint --msg-filename /tmp/commit-msg-draft` — lint the
    draft against the project's gitlint config.
-   The two `awk` rules count line lengths in the draft against
    the 72-char body and 50-char subject conventions. The
    literal-string form (no glob) is required because Bash sees
    the awk script as one quoted argument.

### File counting

-   `wc *` — line, word, and byte counts.
    `wc` emits only counts, never file contents, so unlike
    `head`, `tail`, and `cut` it can't surface a file's data.

## Ask

Rules here force a prompt even when an allow rule or the session's
edit mode would otherwise auto-approve the call. Ask beats allow;
deny still beats ask.

### Writes to `/workspace-notes`

`/workspace-notes` is a separate, shared git repo mounted alongside
the project. Writing there crosses out of this repo into shared
state, so each write gets a checkpoint instead of auto-approval.

-   `Write(//workspace-notes/**)`, `Edit(//workspace-notes/**)`,
    `MultiEdit(//workspace-notes/**)` — prompt before any write to
    the notes repo. A plain deny would block the agent's legitimate
    note-taking; the prompt keeps the human in the loop instead.

### Writes to `/workspace-util`

`/workspace-util` holds editor and tool config mounted from the
host. It defaults to read-write so it works out of the box, but
nothing guarantees a read-only mount, and host editor config can
execute. Guard writes the same way; reads stay open, since reading
that config is useful for suggesting setup changes.

-   `Write(//workspace-util/**)`, `Edit(//workspace-util/**)`,
    `MultiEdit(//workspace-util/**)` — prompt before any write to
    the util mount. Reads aren't gated; only writes get the
    checkpoint.

## Deny

### `CLAUDE.md`, `AGENTS.md`, `.claude/settings.x`

Guard `CLAUDE.md` and `AGENTS.md` wherever they occur.
We don't use `AGENTS.md`, but guard its creation.

-   `CLAUDE.md`, `AGENTS.md`

Guard Claude settings files and explanations,
which would normally only be read from `<project-root>` and `~/`.

-   `.claude/settings.x.json` regular and local
-   `.claude/SETTINGS.x.md` regular and local

### Protect per-user Claude config

`/home/dev/.claude/` (set as `CLAUDE_CONFIG_DIR` in
`compose.yaml`) is Claude Code's per-user state directory. Most
of `~/.claude` is runtime-writable by design — sessions, history, to-dos,
project memory — so it can't be blanket-denied. A handful of
files inside, though, are high-value tamper targets: changing
them changes what Claude does on every invocation.

Deny `Write` and `Edit` for those specific paths, using Claude
Code's `//` prefix for system-absolute paths.

-   `//home/dev/.claude/settings.json` — per-user permissions,
    hooks, and behavior. Modified at post-create by
    `docker/scripts/install-claude-hooks.sh`, not at
    runtime.
-   `//home/dev/.claude/.credentials.json` — OAuth token.
    Rotated by Claude's internal mechanisms, not the `Edit`
    or `Write` tools.
    This path also denies `Read`, the only one here that does:
    it's the one genuine secret, so confidentiality matters, not
    just integrity. Claude Code reads the token at the OS level,
    outside the permission system, so the `Read` deny costs nothing
    and only removes it as an exfil target for the agent's tools.
    The `Read` tool has no built-in secret protection, so without
    this the token reads like any other file.
-   `//home/dev/.claude/statusline-command.sh` — runs on every
    prompt render. Edited from the host, not at runtime.
-   `//home/dev/.claude/hooks/**` — installed hook scripts
    (for example `check-commit-subject.sh`), which run on
    matched tool calls. Deployed at post-create from
    `docker/hooks/` and not touched at runtime.

Bash pattern denies are unsound — the path-specific `Write`/`Edit`
denies above, plus the read-only mount on `/workspace/.claude/`,
are the actual boundary.


### Outward, irreversible commands

Guard the boundary-crossing actions git and the container can't
reverse: pushes, a PyPI publish (version numbers are permanent),
a force-push that rewrites remote history, and flipping the repo
public.
These aren't a security boundary, the same caveat as below applies,
just a guardrail so an agent or a stray command doesn't cross a
one-way door without a checkpoint.

Two severity levels, kept as separate entries on purpose:

-   `git push` and `git push *` — the general guard.
    Both forms are needed: `git push *` doesn't match a bare
    `git push` with no trailing argument.
-   `git push --force*`, `git push -f *`, `git push *--force*` —
    history rewrites, a strictly worse blast radius than a plain
    push.
    Redundant against the general deny while it's in place, but
    they document the distinct severity and survive if the general
    push guard is ever relaxed.

Publish and visibility, each a permanent or wide-reach action:

-   `twine upload *`, `uv publish *` — PyPI publish.
-   `gh repo edit *--visibility*` — toggle repo public.
-   `gh release create *` — cut a public release.

`gh` and `twine` aren't installed in the container today, so those
three are pre-positioned rules rather than active guards.
As with the path denies above, these Bash-pattern denies are
unsound on their own; treat them as a speed bump, not a lock.

Also on git, the container doesn't have githost login keys.
So these are partly documentation, not the real stopper.

### Reads deliberately left open

Only `.credentials.json` gets a `Read` deny. The other protected
paths above (`settings.json`, `statusline-command.sh`, and the
`hooks/**` scripts) keep `Write`/`Edit` denies but no `Read` deny,
on purpose.

-   They aren't secrets. The threat is tampering, an integrity
    concern the `Write`/`Edit` denies and the read-only mount
    already cover. Reading them leaks nothing.
-   The hook scripts are version-controlled in `docker/hooks/`
    (`check-commit-subject.sh`, `lint-on-edit.sh`) and installed
    from there. A `Read` deny on the deployed copy would shield
    nothing the source tree and git history don't already show,
    so it'd be obscurity with no payoff.
-   These hooks are quality gates, not barriers the agent gains
    from evading. Knowing what they check makes the agent comply,
    which is the point.

