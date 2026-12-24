# Tooling for Python

This describes the Python tools and config assumed within typing-latency;
`pyproject.toml` and `uv` manage the packages and tools, creating `.venv/bin`.
`uv` itself needs to be provided by the host or container.
Tools for the documentation are described in `docs/`.

The companion container, `tl-codev`, provides `uv`, its Python interpreter,
and `ruff`.
Syncing the `dev` group provides most of the remaining tools.
`tl-codev` also carries AI guidance for running several of them.

This also touches on tool setup for AI, terminal, or editor.

Four main folders within this repo use Python,
all within the one Python project:

-   `src/`: the host graphing and logging utility.
-   `tests/`: test code for that
-   `tlt_protocol/`: the JSON protocol definition
-   `typings/`: type stubs of some third party libraries.

The core tools are

-   Format/lint: `ruff`
    -   Line length 80, single quotes.
    -   Broad rule selection active
-   Type check: `ty` and mypy, run both, as each catches what the other misses
    -   `ty` — fast; CLI, AI, and Neovim primary; Rust based
    -   mypy — strict, slower; CLI only
    -   Pyright — optional; continuous in VS Code as Pylance,
        `basedpyright` from the CLI on demand

The same root-level config files drive every use method,
so each tool behaves the same no matter where it's run from.

## Tools

These tools are meant to be used on the Python source.
But not all are set up for all dev environments: editor, CLI, AI.
Unless noted, they're dev-group dependencies in the root `pyproject.toml`,
so `uv run --group dev <tool>` installs and runs them.

Tooling base

-   `uv` — package manager, interpreter selection, and tool runner.
    -   Config: `pyproject.toml` — `[tool.uv]`

Core source verification

-   `ruff` — format and lint.
    -   The one tool every environment runs.
    -   Config: `pyproject.toml` — `[tool.ruff]` with
        line length 80, single quotes, and a wide rule selection.
-   `ty` — primary type check.
    -   Fast. The one CLI, AI, and Neovim all use.
    -   Config: `pyproject.toml` — `[tool.ty.environment]`.
    -   No `ignore_missing_imports` equivalent, so an untyped import
        may need a stub in `typings/`, not a config exception.
-   `mypy` — type check strict-mode.
    -   Slow, secondary
    -   CLI only. The pair miss different things, so run both.
        `mypy.ini` ignores untyped imports, leaving `ijson` and
        `cpuinfo` fully `Any`,
        while `ty` reads their source and still catches a
        misspelled attribute.
    -   Config: `mypy.ini` — `strict = True` on Python 3.14.

Optional, run on demand

-   `pylint` — the non-type checks the others skip.
    -   CLI only.
    -   Config: `pylintrc`, legacy format, at the repo root.
-   Pyright — type check: strict.
    -   The `Pylance` version is run continuously by VS Code.
    -   The `basedpyright` version runs from the CLI.
        Install is \~270 MB (`basedpyright` \~70 MB + Node \~200 MB).
        Not installed by default.
        Optional for the AI or human.
    -   It isn't in the dev group; run it with `uv run --with basedpyright`.
    -   It's a way to get Pyright diagnostics in CLI / AI where the VS Code
        extension isn't accessible.
        Not wired into Neovim — it duplicates `ty`'s coverage.
    -   Mainly used on the local stubs in `typings/`, whose
        pyright diagnostics `ty` and mypy don't emit. See `typings/README.md`.
    -   Config: `pyrightconfig.json`, shared by both.

Testing

-   `pytest` — Test runner.
    -   Config: `pyproject.toml` `[tool.pytest.ini_options]` — `testpaths`
    -   Coverage through `pytest-cov` is on by default,
        over `typing_latency` and `tlt_protocol`.
        Add `--no-cov` to skip it.
        It doesn't follow the subprocess the CLI tests start,
        so the lines only those tests reach count as missed.

Supporting, in the dev group but optional

-   `snakeviz` — profile viewer, run ad hoc.

### Configuration files

All Python tool configurations live at the repo root:

-   `pyproject.toml`
    -   `ruff` (`[tool.ruff*]`)
    -   `ty` (`[tool.ty.*]`)
    -   project metadata, dependency groups
-   `pyrightconfig.json`
    -   `pyright` / Pylance / `basedpyright`
    -   Kept outside `pyproject.toml` so the VS Code Pylance
        extension finds it
    -   `typeCheckingMode` is `strict`; the same setting in
        `.vscode/settings.json` is commented out, so this file
        is the single source of truth across every consumer
-   `pylintrc`
    -   `pylint` settings (legacy, CLI only)
-   `mypy.ini`
    -   strict settings
    -   Per-package overrides for untyped third-party packages.
        Each override buys a green run by dropping that module to
        `Any`, so `ty` is what still checks it.

## Use environments: editors, CLI, and AI

We look at these use environments

-   CLI: AI agents and human checks; the canonical invocation path
-   Neovim on host (primary editor)
-   VS Code on host (secondary all-in-editor)
-   Neovim in container (primary editor)

### Tool use per environment

Neovim doesn't run a Pyright-family checker;
`ty` alone covers the type-check role in Neovim.
VS Code on the host runs the Pylance extension.

-   AI / CLI
    -   ruff → ruff → ty, mypy
    -   Command sequence

    ```bash
    uv run --group dev ruff format src/
    uv run --group dev ruff check src/
    uv run --group dev ty check src/
    uv run --group dev mypy src/
    ```

    Plus `basedpyright` ad-hoc, for a pyright-family check that
    AI and CLI flows can reach (the VS Code Pylance extension
    isn't externally invokable). Run via `uv run --with`, not in
    the dev group — first run lands \~270 MB into the uv cache,
    subsequent runs are cached.

    ```bash
    uv run --with basedpyright basedpyright src/
    ```

-   Neovim (host)
    -   ruff → ruff → ty
    -   Primary editor
    -   Format / lint: Ruff LSP (`ruff server`)
    -   Type check: `ty`
    -   Tool installs managed by Mason

-   VS Code (host)
    -   ruff → ruff → Pylance
    -   The more mainstream host editor
    -   Format / lint: Ruff via the official Ruff VS Code extension
    -   Type check: Pylance
    -   Extensions: Python, Pylance, Ruff.
    -   `.vscode/settings.json`
        -   editor wiring: interpreter path, default formatter
        -   `python.analysis.typeCheckingMode` is commented out;
            `pyrightconfig.json` is the source of truth

-   Neovim (container)
    -   Real work: A full configuration linked from `tl-codev` container's
        `/workspace/util` when needed.
    -   Light reading or administration: `~/.config/nvim-lite.lua`.

