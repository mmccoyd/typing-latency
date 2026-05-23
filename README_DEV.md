# Developer setup

How you work with this project depends on how deep your change goes,
from a few lines edited in the browser to full AI-assisted development
inside the container. Pick the path that matches your change.

## Simple edits with the GitHub web interface

The lightest path, with nothing to install.
It fits the most common change:
configuring the firmware for one of the 100+ microcontroller boards
that can be used,
but that isn't provided as prebuilt firmware.
You fork the repo,
edit two template blocks through the GitHub web editor,
and let continuous integration build a firmware image to flash.

The blocks to copy and edit are the `[env:my_<board>]` board
environment in `tlt_firmware/platformio.ini` and the matching
`ARDUINO_<BOARD>` pin block in
`tlt_firmware/lib/tlt_common/src/config.h`.

> **TODO (after this branch):** step-by-step — fork, edit the two
> template blocks, then download and flash the firmware image. This
> path depends on the firmware CI build, in progress on another
> branch. The detailed board walkthrough lives in the build docs,
> `docs/source/02_build/others.md`.

## Simple edits with VS Code (no AI)

A richer path for the same board configuration with a local
build-and-flash loop, or for tweaking the Python graphing
or the firmware refresh-rate options.
It suits anyone comfortable with VS Code who'd rather work locally than
in the browser. No AI agent and no container are involved.

Clone the repo, open it on the host, and edit firmware or Python
directly: PlatformIO handles firmware builds and uploads, and `uv`
runs the Python utility. Activate the git hooks once after cloning —
see [Manual setup (non-container)](#manual-setup-non-container).

> **TODO (after this branch):** flesh out the firmware (PlatformIO
> build and upload) and Python (`uv run`) loops, linking
> `tlt_firmware/README.md` and the build docs.

## Deep edits in the container with AI

The full development environment, and the path for substantial work
across firmware, the host utility, and the docs. Claude Code runs in a
sandboxed container with the complete toolchain, an egress firewall,
and read-only governance mounts that bound what the agent can change.
In practice that's the maintainer, and the occasional brave soul.

Start it from the host with the `./tlt` wrapper around `docker compose`:

```bash
./tlt up -d           # start the container detached
./tlt exec dev zsh    # enter the container
```

The host editor opens `/workspace` as a plain folder over the bind
mount; no editor server runs inside the container. See
`docker/README.md` for the security posture and
`docker/CONTAINER_USE.md` for the daily flow.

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

VS Code uses Pylance (pyright-based) for inline squiggles. `pyright` isn't
installed as a separate CLI tool — the Python package requires Node.js which
isn't in the container. `ty` covers the same ground and is faster.

## Manual setup (non-container)

If not using the devcontainer, activate the git hooks after cloning:

```bash
git config core.hooksPath .githooks
```

This wires up the `commit-msg` hook that enforces the 50-character subject line limit.
