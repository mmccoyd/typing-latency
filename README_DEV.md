# Developer Setup

## Recommended: dev container via docker compose

The dev container ships the full environment — compiler toolchain,
Python deps, PlatformIO, firewall, and git hooks. Start it from the
host with the `./tlt` wrapper around `docker compose`:

```bash
./tlt up -d           # start the container detached
./tlt exec dev zsh    # enter the container
```

Open the repo in your host editor (VS Code, Neovim, or any other)
as a plain folder on the host filesystem. Edits cross via the
`/workspace` bind mount; no editor server runs inside the
container. See `dev_docs/container_use.md` for the daily flow and
the rationale behind keeping the host editor outside the
container.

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

## Type checking

Two CLI type checkers are in dev deps — run both, they catch different things:

```bash
uv run --group dev ty check src/   # Astral's Rust-based checker (fast)
uv run --group dev mypy src/       # mypy strict mode (thorough)
```

VS Code uses Pylance (pyright-based) for inline squiggles. `pyright` is not
installed as a separate CLI tool — the Python package requires Node.js which
is not in the container. `ty` covers the same ground and is faster.

## Manual setup (non-container)

If not using the devcontainer, activate the git hooks after cloning:

```bash
git config core.hooksPath .githooks
```

This wires up the `commit-msg` hook that enforces the 50-character subject line limit.
