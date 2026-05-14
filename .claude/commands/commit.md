---
description: "Commit currently staged changes using project conventions. Reads the staged diff, drafts a message, validates with gitlint, and presents for approval. Optional arg: subject hint, e.g. `/commit fix(board): foo`."
---

Run the project commit workflow against currently staged changes.

## Preconditions

If `git diff --cached` is empty, stop and tell the user nothing is staged.
This skill doesn't stage files — staging is the user's (or your) decision
before invocation.

## Structure to draft against

    <type>(<optional scope>): <subject>     # ≤50 chars

    Why: <1- or 2-line summary ending in a period.>
    <Optional details — prose, or bullets when enumerating, capitalized,
    no blank line.>

    What: <brief factual summary header of what was modified, if needed>
    - Factual summary notes for area one that wraps to new lines when
      needed.
    - Factual summary notes for area two
    - More bullets at the same level as needed

    Co-developed-by: Claude <model> <cli-version>

Body lines wrap at 72. When a body block enumerates two or more
parallel items, bullet them with `- item` (one space) rather than
running them as prose sentences — commit bodies rarely nest, so the
project's wider `-   item` Markdown convention isn't used here.
Conventional prefixes: `fix:`, `feat:`, `chore:`, `docs:`,
`refactor:`, `style:`, `test:`, `perf:`. Scope and staging guidance
are in `.claude/CLAUDE.md` ("Committing"). Rule rationale lives in
`dev_docs/ai_setup/commit_message_rules.md`.

## Steps

1.  Read the staged diff: `git diff --cached --stat` then
    `git diff --cached`. The diff tells you what changed; the prior turns
    tell you why — the problem, the alternatives considered, the user
    feedback that led here. Ground the description in the diff, but draw
    the Why from memory of how the change was decided.

2.  Draft per the structure above. If `$ARGUMENTS` is non-empty, treat it
    as a subject hint or constraint.

3.  Capture the Claude Code version literally:

    ```bash
    claude --version
    ```

    Embed the value into the trailer. Use the human model name (for
    example, Sonnet 4.6, Opus 4.7), no angle brackets. Never embed
    `$(...)` — it doesn't evaluate inside `git commit -m`.

4.  Validate and revise silently — don't show the user any draft until
    gitlint is clean.

    Use the **Write tool** to put the draft at `//tmp/commit-msg-draft`.
    (Leading `//` is filesystem-absolute in Claude Code permission rule
    patterns; resolves to system `/tmp/` on Linux. Write-to-existing-file
    is gated by the `Edit(...)` rule, not `Write(...)` — Claude Code
    routes writes that overwrite an existing file through Edit-permission
    approval. The matching rule in `.claude/settings.json` is therefore
    `Edit(//tmp/commit-msg-draft)`. The Bash gitlint invocation below
    uses single `/tmp/...` since Bash rules are exact-string, not
    gitignore-style.)
    Write isn't gated by Bash permissions, so this avoids the
    multi-line glob-matching issues that bash heredoc forms hit. On
    revision passes the file already exists; Read it first per the
    Write tool's contract, then overwrite.

    Lint:

    ```bash
    gitlint --msg-filename /tmp/commit-msg-draft
    ```

    On violations, revise and re-run. Cap at three passes. Only surface
    something to the user when:
    -   gitlint passes — go to step 5 with the clean message
    -   the cap hits — surface the remaining errors and stop

5.  Show the validated message exactly once and get approval. The user
    should see a single polished proposal, not the revision history.

6.  Commit with a HEREDOC so newlines and quoting are preserved:

    ```bash
    git commit -m "$(cat <<'EOF'
    <subject>

    <body>

    Co-developed-by: Claude <model> <cli-version>
    EOF
    )"
    ```
