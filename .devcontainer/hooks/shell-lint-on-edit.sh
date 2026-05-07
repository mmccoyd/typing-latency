#!/bin/bash
# Claude Code PostToolUse hook — lint *.sh files after Edit/Write/MultiEdit.
# Wired in .claude/settings.json (project-committed). Reads the tool
# invocation JSON on stdin and surfaces findings via stderr with exit 2,
# so Claude sees them and can self-correct in the same turn.
#
# Same checks as the .githooks/pre-commit safety net — this one runs
# earlier in the loop (right after the edit) for faster AI feedback.
set -euo pipefail

# Pull the edited path out of the JSON payload Claude Code feeds.
# .tool_input.file_path is set for Edit, Write, and MultiEdit.
input=$(cat)
file=$(echo "$input" | jq -r '.tool_input.file_path // empty')

# Lint only .sh files; bail silently otherwise so unrelated edits
# don't pay the cost.
case "$file" in
    *.sh) ;;
    *) exit 0 ;;
esac
# Edit could have been a delete, or the path could be outside the
# tree; either way, nothing to lint.
[ -f "$file" ] || exit 0

# Tool presence: the dev container ships both. If the hook is somehow
# invoked without them on PATH, fail open (exit 0) — surfacing a hook
# error to the model would be worse than skipping.
for tool in shfmt shellcheck jq; do
    command -v "$tool" > /dev/null 2>&1 || exit 0
done

issues=0

# shfmt: -d captures the would-be diff and exits non-zero on any change.
# Flags duplicated from dev_docs/editor_vscode.md.
if ! diff_out=$(shfmt -d -i 4 -ci -sr "$file"); then
    {
        echo "shfmt: $file is not in project format."
        echo "  Project flags: -i 4 -ci -sr"
        echo "  Fix: shfmt -i 4 -ci -sr -w $file"
        echo "  Diff:"
        echo "$diff_out"
    } >&2
    issues=1
fi

# Lint at shellcheck's default (style) level — see the matching
# comment in .githooks/pre-commit for the rationale. Scripts pass
# at this bar today, so a new firing is a real regression rather
# than chatter. Avoid the literal prefix that shellcheck parses
# as an inline directive (SC1072/SC1073).
if ! lint_out=$(shellcheck "$file" 2>&1); then
    {
        echo "shellcheck: $file has issues:"
        echo "$lint_out"
    } >&2
    issues=1
fi

# Exit 2 routes stderr back to the model as actionable feedback.
[ "$issues" -eq 0 ] || exit 2
