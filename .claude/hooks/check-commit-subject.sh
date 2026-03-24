#!/bin/bash
# Block git commits where the subject line exceeds 50 characters.
# Reads the heredoc form: git commit -m "$(cat <<'EOF'\nSUBJECT\n...EOF\n)"

INPUT=$(cat)
COMMAND=$(echo "$INPUT" | jq -r '.tool_input.command')

# Only act on git commit commands
if ! echo "$COMMAND" | grep -q 'git commit'; then
    exit 0
fi

# Extract subject: first non-empty line after <<'EOF'
SUBJECT=$(echo "$COMMAND" | awk "/<<'EOF'/{found=1; next} found && NF{print; exit}")

if [ -z "$SUBJECT" ]; then
    exit 0
fi

LEN=${#SUBJECT}
if [ "$LEN" -gt 50 ]; then
    echo "Commit subject is $LEN chars (max 50): $SUBJECT" >&2
    exit 2
fi

exit 0
