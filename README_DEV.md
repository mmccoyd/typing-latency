# Developer setup

GitHub's built-in web-based editors likely suffice for
configuration tweaks and firmware rebuilds;
which is what most people would need.

For deeper or broader edits, two more involved options are available:

-   VS Code on a local clone of the repository provides a richer
    environment, though with no AI preconfigured.
    It's likely the easiest for tweaking the Python graphing code.
-   AI assistance for deeper co-development is configured in
    a Docker container with the full build and test chain plus Neovim.
    But is intended for a dedicated host machine.

## Edit depth

### Simple edits in the GitHub web based editors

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

### Edits with VS Code locally (no AI)

A richer path for the same board configuration with a local
build-and-flash loop,
or for tweaking the graphing or firmware code.
It suits anyone comfortable with VS Code who'd rather
work locally than in the browser.
For ongoing changes,
this has a more streamlined workflow than the web editors for
seeing the changes live on the device or in the graphing utility.
No AI agent nor Docker container are involved.

Clone the repo, open it on the host, and edit firmware or graphing
code directly.
PlatformIO handles firmware builds and flashing;
while `uv` runs the Python utility.

### Edits on a dedicated machine in the container with AI

The full development environment, and the path for substantial 
AI-assisted work across the firmware, the host utility, and the docs. 
In practice that's the maintainer.

> [!WARNING]
> The Docker development container
> is only designed for use on a
> *dedicated isolated physical machine*,
> used just for working on the latency tester
> and as the host for the Docker development container
> with the AI agent.
> The container protections, against an AI-agent gone rogue,
> are decent for that use.
> The container protections aren't designed for use on a machine
> where leaks, contamination, or destruction would matter.

Claude Code runs in a
rootful sandboxed container with the complete toolchain,
an egress firewall,
and read-only governance mounts that bound what the agent can change.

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

