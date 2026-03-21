# Devcontainer — Agent Context

## Purpose

This devcontainer is a Claude Code sandbox for **C++ and Python** development. It is not a Node/JavaScript project. It runs as user `dev` on a `debian:bookworm-slim` base image.

## Origin and migration

This started as [Anthropic's default Node-based Claude Code devcontainer](https://github.com/anthropics/claude-code). It has been progressively migrated:

- Base image migrated from `node:20` to `debian:bookworm-slim`; user renamed from `node` to `dev`
- Claude Code is installed via the native installer (`curl -fsSL https://claude.ai/install.sh | bash`), not `npm install -g`
- C++ toolchain added: `clang`, `clangd`, `cmake`, `ninja`, `gdb`, `lldb`, `valgrind`, `ccache`, `bear`
- Python toolchain added: `python3`, `pip`, `venv`, `python3-dev`
- VSCode extensions configured for clangd, CMake Tools, and Python/Pylance/Black
- `git-delta` installed natively from GitHub releases (not npm)
- Firewall (`init-firewall.sh`) restricts outbound network access to an allowlist

## Claude Code versioning

Auto-update is disabled (`DISABLE_AUTOUPDATER=1`) to avoid startup churn in short-lived containers. The Claude version is pinned to whatever was current when the image was built. The build date is recorded in `/home/dev/.container-build-date`.

**Staleness check:** If the user reports issues that could be version-related, or at the start of a session where it seems relevant, check the build date:

```bash
cat /home/dev/.container-build-date
```

If the image is more than two weeks old, suggest rebuilding the container to pick up a fresh Claude install. The release channel should be set to `stable` via Claude settings (`autoUpdatesChannel`).

## What to avoid

- Do not introduce npm packages or Node scripts to solve problems that have native solutions
- Do not assume this is a JavaScript/TypeScript project

## Before committing

Always review the staged diff before writing the commit message:

1. Run `git diff --cached` and read every changed file
2. Verify the message accurately covers all changes — nothing omitted, nothing overstated
3. Check the Why and What lines reflect the actual motivation, not just mechanics
4. Confirm the `Co-developed-by` trailer uses a literal version string (run `claude --version` first, then paste the value — do not embed `$(...)` substitutions)
5. Show the user the proposed message and get approval before running `git commit`

## Commit conventions

Commits in this repo should use this structure:

```
<short subject — what changed, one line>

Why: <reason for the change — what problem it solves or what state it moves away from>

What: <brief description of the concrete change made>

Co-developed-by: Claude <model> <cli-version>
```

- Subject line: max 50 characters, **conventional commits** prefix required:
  `fix:` `feat:` `chore:` `docs:` `refactor:` `style:` `test:` `perf:`
  Add a **scope** in parentheses when it adds useful context: `fix(board): ...`
  Omit scope when it would be redundant (e.g. `docs(docs):` adds nothing).
  The devcontainer scope is `dev`: `chore(dev):` or `docs(dev):` — almost never anything else.
  Example: `fix: handle None from psutil.cpu_count()`
  Example with scope: `chore(dev): preseed PlatformIO cache in Dockerfile`
- **Why** is the most important part — capture the motivation, not just the mechanics
- **What** is a brief factual summary of what was modified
- Include the `Co-developed-by` trailer whenever Claude co-developed the commit
- The trailer captures both the Claude model and the Claude Code version in one line:
  `Co-developed-by: Claude Sonnet 4.6 via Claude Code 2.1.74`
  Run `claude --version` to get the version; use the human model name (e.g. Sonnet 4.6, Opus 4.6).
  No angle brackets needed — we're not putting an email there, so the `<email>` convention doesn't apply.
- **Do not embed shell substitutions** like `$(...)` in the trailer — they are not evaluated inside `git commit -m` and will appear as literal text in the commit log. Run the command separately, capture the value, then interpolate it into the message.

## Rebasing

Always use `--committer-date-is-author-date` when rebasing:

```bash
git rebase --committer-date-is-author-date -i <base>
```

Reason: rebase updates committer date to "now" by default, but author date is the
meaningful one (when the work happened). Many tools display committer date, so without
this flag, rebased commits appear newer than they are.

## Documentation files

The `.devcontainer/` directory contains documentation that must stay in sync with
the config and scripts it describes. When modifying a file, check whether any of
these docs need updating and suggest the change:

| Doc | Describes |
|-----|-----------|
| `README.md` | developer orientation — workspace layout, notes folder setup |
| `DEVCONTAINER.md` | `devcontainer.json` settings reference |
| `FIREWALL.md` | `init-firewall.sh` rules, domain allowlist, startup sequence |
| `FIREWALL_HARDENING_WHY.md` | design rationale vs Anthropic upstream |
| `OAUTH_LOGIN.md` | Claude Code OAuth login flow and token persistence |
| `AGENTS.md` | this file — dev environment overview for agents |

## Tooling summary

| Layer | Tools |
|---|---|
| Shell | zsh + powerlevel10k, fzf, ripgrep, fd |
| C++ | clang/clangd, cmake, ninja, gdb, lldb, valgrind, ccache, bear, clang-format, clang-tidy |
| Python | python3, pip, venv |
| Git | git, gh, git-delta (side-by-side diffs) |
| Editor | vim (default), VSCode with clangd + CMake + Python extensions |
| Network | iptables/ipset firewall, allowlist-only egress |
