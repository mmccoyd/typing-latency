#!/bin/bash
# Claude Code PostToolUse hook — lint shell scripts and Dockerfiles
# after Edit/Write/MultiEdit. Wired in .claude/settings.json
# (project-committed). Reads the tool invocation JSON on stdin and
# surfaces findings via stderr with exit 2, so Claude sees them and
# can self-correct in the same turn.
#
# Same checks as the .githooks/pre-commit safety net — this one runs
# earlier in the loop (right after the edit) for faster AI feedback.
#
# Dispatch by basename:
#   *.sh         → shfmt + shellcheck
#   Dockerfile*  → hadolint
#
# Required tools: jq (for input parsing), shfmt, shellcheck, hadolint.
# All four ship with the dev container. If any are missing we exit 0
# (fail open) rather than surface a hook error to the model.
set -euo pipefail

for tool in jq shfmt shellcheck hadolint; do
    command -v "$tool" > /dev/null 2>&1 || exit 0
done

# Pull the edited path from the JSON Claude Code feeds.
input=$(cat)
file=$(echo "$input" | jq -r '.tool_input.file_path // empty')
[ -n "$file" ] || exit 0
# Edit could have been a delete; nothing to lint.
[ -f "$file" ] || exit 0

# Choose lint kind by basename. Bail silently on anything else.
base=$(basename -- "$file")
case "$base" in
    *.sh) kind=shell ;;
    Dockerfile | Dockerfile.*) kind=docker ;;
    *) exit 0 ;;
esac

issues=0

case "$kind" in
    shell)
        # shfmt: -d captures the would-be diff and exits non-zero on
        # any change. Flags duplicated from dev_docs/editor_vscode.md.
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

        # Lint at shellcheck's default (style) level — see the
        # matching comment in .githooks/pre-commit for the rationale.
        # Avoid the literal prefix that shellcheck parses as an inline
        # directive (SC1072/SC1073).
        if ! lint_out=$(shellcheck "$file" 2>&1); then
            {
                echo "shellcheck: $file has issues:"
                echo "$lint_out"
            } >&2
            issues=1
        fi
        ;;
    docker)
        # Project suppressions live in .hadolint.yaml at the repo
        # root; hadolint picks it up via cwd lookup.
        if ! lint_out=$(hadolint "$file" 2>&1); then
            {
                echo "hadolint: $file has issues:"
                echo "$lint_out"
            } >&2
            issues=1
        fi
        ;;
esac

# Exit 2 routes stderr back to the model as actionable feedback.
[ "$issues" -eq 0 ] || exit 2
