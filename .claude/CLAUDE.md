# Agent conventions

Avoid filler affirmations ("great question", "excellent work", etc.) — direct feedback is more useful.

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
