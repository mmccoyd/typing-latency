#!/bin/bash
# Install Claude Code hook entries into ~/.claude/settings.json.
# Safe to run repeatedly — merges rather than replaces existing settings.
# Called from devcontainer.json postCreateCommand after workspace mounts.

SETTINGS="$HOME/.claude/settings.json"
HOOK_CMD="/workspace/.claude/hooks/check-commit-subject.sh"

# Ensure settings file exists with at least an empty object
if [ ! -f "$SETTINGS" ]; then
    echo '{}' > "$SETTINGS"
fi

# Merge hook config in. jq * replaces arrays so this is idempotent.
jq --arg cmd "$HOOK_CMD" '
  . * {
    "hooks": {
      "PreToolUse": [
        {
          "matcher": "Bash",
          "hooks": [
            { "type": "command", "command": $cmd }
          ]
        }
      ]
    }
  }
' "$SETTINGS" > /tmp/claude-settings.tmp && mv /tmp/claude-settings.tmp "$SETTINGS"

echo "Claude Code hooks installed in $SETTINGS"
