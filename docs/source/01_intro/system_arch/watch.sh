#!/bin/bash
# Watch for .pikchr changes and re-render automatically.
# Usage: ./watch.sh
#
# Requires: inotifywait (inotify-tools) or falls back to polling.
# Uses PIKCHR env var or /tmp/pikchr or pikchr on PATH.

set -euo pipefail

DIR="$(cd "$(dirname "$0")" && pwd)"
STATIC_DIR="$DIR/../../_static/intro"

render_all() {
    for src in "$DIR"/*.pikchr; do
        [ -f "$src" ] || continue
        base="$(basename "${src%.pikchr}")"
        echo "$(date +%H:%M:%S) rendering $base.pikchr ..."
        PIKCHR="${PIKCHR:-}" bash "$DIR/render.sh" "$src" "$DIR/$base.svg"
        cp "$DIR/$base.svg" "$STATIC_DIR/$base.svg"
        echo "  → $base.svg copied to _static/intro/"
    done
}

# Initial render
render_all

if command -v inotifywait &>/dev/null; then
    echo "Watching *.pikchr for changes (inotifywait) ..."
    while inotifywait -q -e close_write "$DIR"/*.pikchr; do
        render_all
    done
else
    echo "inotifywait not found — falling back to 1s polling ..."
    declare -A mtimes
    # Seed mtimes
    for src in "$DIR"/*.pikchr; do
        [ -f "$src" ] || continue
        mtimes["$src"]="$(stat -c %Y "$src")"
    done
    while true; do
        sleep 1
        changed=0
        for src in "$DIR"/*.pikchr; do
            [ -f "$src" ] || continue
            cur="$(stat -c %Y "$src")"
            prev="${mtimes["$src"]:-0}"
            if [ "$cur" != "$prev" ]; then
                mtimes["$src"]="$cur"
                changed=1
            fi
        done
        if [ "$changed" -eq 1 ]; then
            render_all
        fi
    done
fi
