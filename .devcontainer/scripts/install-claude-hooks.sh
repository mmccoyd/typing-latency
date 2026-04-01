#!/bin/bash
# Install Claude Code hook entries into ~/.claude/settings.json.
# Safe to run repeatedly for the settings 
# — merges rather than replaces existing settings.
# Silently overwrites any existing hook, though preserves old timestamp.
# Called from devcontainer.json postCreateCommand after workspace mounts.

SETTINGS="$HOME/.claude/settings.json"
HOOK_DIR="$HOME/.claude/hooks"
HOOK_CMD="$HOOK_DIR/check-commit-subject.sh"

# Deploy hook script from hooks/ into ~/.claude/hooks/
mkdir -p "$HOOK_DIR"
cp -p /workspace/.devcontainer/hooks/check-commit-subject.sh "$HOOK_CMD"
chmod +x "$HOOK_CMD"

# Ensure settings file exists with at least an empty object
if [ ! -f "$SETTINGS" ]; then
    echo '{}' > "$SETTINGS"
fi

# Merge hook config in. jq * replaces arrays so this is idempotent.
TMPFILE=$(mktemp)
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
' "$SETTINGS" > "$TMPFILE" && mv "$TMPFILE" "$SETTINGS"

echo "Claude Code hooks installed in $SETTINGS"
