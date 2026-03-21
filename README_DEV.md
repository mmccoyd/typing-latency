# Developer Setup

## Recommended: devcontainer

Open the repo in VS Code with the Remote Containers extension. The devcontainer
handles the full environment automatically — compiler toolchain, Python deps,
PlatformIO, firewall, and git hooks.

## Python in the terminal

The project uses `uv` for Python management. There are two ways to get Python
available in a terminal session:

**Activate the project venv** (for interactive use — gives you `python3`, `pip`, etc.):

```bash
source .venv/bin/activate
```

**Use `uv run`** (for one-off commands without activating):

```bash
uv run python
uv run --group dev pytest
```

VS Code integrated terminals pick up the interpreter automatically via
`python.defaultInterpreterPath` in `.vscode/settings.json` — no manual activation
needed there.

## Manual setup (non-container)

If not using the devcontainer, activate the git hooks after cloning:

```bash
git config core.hooksPath .githooks
```

This wires up the `commit-msg` hook that enforces the 50-character subject line limit.
