#!/usr/bin/env bash
# Run basedpyright in strict mode on src/ and filter out third-party
# pyarrow stub noise (reportUnknown* errors), so what remains is the
# real strict-mode signal.
#
# This is the CLI / AI ad-hoc analogue of switching VSCode's Pylance to
# strict — but with the pyarrow Unknown* fog dropped so the surviving
# diagnostics are worth reading.
#
# Source lives at .devcontainer/scripts/python-check-strict.sh and is
# installed by the Dockerfile to /usr/local/bin/python-check-strict.sh
# (root-owned, mode 0755). Invoke by absolute path: the
# Bash-permission allow-rule pins the absolute form,
# so PATH-shadowing can't swap a bare-name lookup for a different binary.
# For a user shell or tool, a bare-name invocation still works.
#
# Usage:
#   /usr/local/bin/python-check-strict.sh                  # scans src/
#   /usr/local/bin/python-check-strict.sh src/typing_latency/trial.py
#
# Output format (one diagnostic per line, quickfix-ready):
#   path:line:col: severity: message [rule]
#
# Neovim (Trouble.nvim quickfix) invocation:
#   :setlocal makeprg=/usr/local/bin/python-check-strict.sh
#   :setlocal errorformat=%f:%l:%c:\ %t%*[a-z]:\ %m
#   :make | Trouble qflist
#
# Or, one-shot from the shell:
#   nvim -q <(/usr/local/bin/python-check-strict.sh) -c 'copen'
#
# Initial run pulls basedpyright + bundled Node (~270 MB) into the uv
# cache; subsequent runs are cached.

set -euo pipefail

# Resolve repo root via git so the script works from any cwd inside the
# repo, including when invoked from /usr/local/bin/.
if ! repo_root=$(git rev-parse --show-toplevel 2> /dev/null); then
    echo "python-check-strict.sh: must be run from inside the repo" >&2
    exit 2
fi

# Strict config lives at <repo_root>/pyrightconfig.strict.json — committed
# alongside pyrightconfig.json (standard mode, source of truth for VSCode /
# Pylance). Keeping it in the repo lets stubPath default to <repo_root>/typings,
# and lets a dev or IDE invoke the same config directly.
config="$repo_root/pyrightconfig.strict.json"
if [ ! -f "$config" ]; then
    echo "python-check-strict.sh: missing $config" >&2
    exit 2
fi

# Temp file for raw JSON output (too big for an env var on full-tree runs).
raw_json=$(mktemp -t basedpyright.out.XXXXXX.json)
trap 'rm -f "$raw_json"' EXIT

# Default scan root if no paths supplied.
if [ "$#" -eq 0 ]; then
    set -- src
fi

cd "$repo_root"

# Run basedpyright with JSON output. basedpyright exits non-zero on any
# diagnostic — capture and decide ourselves based on the post-filter
# count, so a clean strict run after filtering exits 0.
set +e
uv run --quiet --with basedpyright basedpyright \
    -p "$config" --level error --outputjson "$@" \
    > "$raw_json" 2> /dev/null
status=$?
set -e

# Empty file with non-zero status means basedpyright failed to launch
# (config error, missing interpreter, etc.) — surface it directly.
if [ ! -s "$raw_json" ]; then
    echo "basedpyright produced no output (exit $status)" >&2
    exit "$status"
fi

# Filter via Python; path passed through env var, contents via file
# (full-tree JSON output is too big for ARG_MAX on some systems).
export BPR_JSON_FILE="$raw_json"
python3 << 'PY'
import json
import os
import sys

with open(os.environ['BPR_JSON_FILE']) as fh:
    data = json.load(fh)

# pyarrow's published stubs are incomplete, so every member access turns
# into an Unknown*. Treat the whole family as third-party stub noise.
NOISE = {
    'reportUnknownMemberType',
    'reportUnknownVariableType',
    'reportUnknownArgumentType',
    'reportUnknownParameterType',
}

kept = 0
for d in data.get('generalDiagnostics', []):
    if d.get('rule') in NOISE:
        continue
    kept += 1
    start = d['range']['start']
    # basedpyright ranges are 0-indexed; quickfix expects 1-indexed.
    line = start['line'] + 1
    col = start['character'] + 1
    msg = d['message'].splitlines()[0]
    rule = d.get('rule', '')
    suffix = f' [{rule}]' if rule else ''
    print(f'{d["file"]}:{line}:{col}: {d["severity"]}: {msg}{suffix}')

s = data.get('summary', {})
total = s.get('errorCount', 0) + s.get('warningCount', 0)
print(
    f'# basedpyright strict: {kept} kept, {total - kept} filtered '
    f'(reportUnknown*); {s.get("filesAnalyzed", 0)} files in '
    f'{s.get("timeInSec", 0):.1f}s',
    file=sys.stderr,
)

# Exit code reflects post-filter findings, not raw basedpyright count.
sys.exit(1 if kept else 0)
PY
