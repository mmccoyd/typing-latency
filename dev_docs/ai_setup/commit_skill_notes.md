# Design notes for the `/commit` skill

Notes about the `/commit` skill that aren't part of the prompt sent to
the agent. Lives here so the skill body stays focused on what the
agent should do.

## Approval-prompt flow (target)

The user should see exactly one approval prompt per commit
— the final, `gitlint-clean` message —
plus the unavoidable command-controller prompt for `git commit`.
No mid-loop drafts.

## Skill design

To achieve that, the skill writes the commit message to a known temp
file with commands that can be pre-approved in a closed form, below.
That file is fed to the `gitlint` tool and then to git commit.

## Allowlist for a zero-prompt validate loop

To suppress all permission prompts inside the validate-revise loop,
add to `.claude/settings.json` `permissions.allow`:

-   `Edit(//tmp/commit-msg-draft)` — gates the Write tool,
    whether the file exists or not.
    Claude Code is routing Write-to-existing-file
    through the `Edit` permission, not apparently `Write`,
    so a literal
    `Write(...)` rule is a no-op for this case (verified empirically
    in CLI 2.1.119). The official docs at
    [code.claude.com/docs/en/permissions.md][permissions-docs] list
    `Read` and `Edit` rule patterns but never `Write`.
-   `Read(//tmp/commit-msg-draft)` — required by the Write tool's
    contract when the `tmp` file already exists from a prior run.
-   `Bash(gitlint --msg-filename /tmp/commit-msg-draft)` — the lint
    step.

The double-slash on the Read/Edit paths is required: in Claude
Code's permission matcher, `/tmp/...` (single slash) is interpreted
as relative to the project root, so the rule actually targets
`/workspace/tmp/...` and never matches the real `/tmp/`. Use
`//tmp/...` for true absolute filesystem paths.

[permissions-docs]: https://code.claude.com/docs/en/permissions.md

Matching a `cat > file < HEREDOC` doesn't work.
Bash-permission globs don't match across `heredoc` newlines,
so multiline drafts always tripped a prompt regardless of the glob
shape. The Write tool sidesteps Bash-permission matching entirely.

## Pre skill prompts

Permission prompts the user sees *before* `/commit` is invoked are
for the agent's pre-commit work — Read/Edit/Write on working-tree
files, `git add`, and so on. The `/commit` skill only takes over
once staging is done. If those prompts are noisy, address them
separately; they're not the skill's concern.
