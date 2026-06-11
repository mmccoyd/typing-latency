# Tooling for Python

This sketches the format, lint, and type check
tools the project is configured around,
and how they might be used by the AI or in a terminal or editor.

The core tools are

-   Format/lint: `ruff`
    -   Line length 80, single quotes.
    -   Broad rule selection active
-   Type check
    -   `ty` — fast; CLI, AI, and Neovim primary; Rust based
    -   Pyright — VS Code: Pylance. Others: `basedpyright` as option.

The core tools are installed in the container and others can be added.
The same root-level config files drive every use method,
so each tool behaves the same no matter where it's run from.

## Editors, CLI, and AI

We look at these use environments

-   CLI: AI agents and human checks; the canonical invocation path
-   VS Code on host (secondary all-in-editor)
-   VS Code in container
-   Neovim on host (primary editor)
-   Neovim in container (light-duty, not the full stack)

## Tools

The tools `ruff` and `ty` are installed via `uv`
as dev-group dependencies in `pyproject.toml` `[dependency-groups].dev`.
Pylance is installed by VS Code.

Extra options:

-   `basedpyright` — Pyright fork shipped as a Python wheel; pulls
    `nodejs-wheel-binaries`, so no system Node needed.
    Install footprint ~270 MB (`basedpyright` \~70 MB + Node \~200 MB).
    Reads the same `pyrightconfig.json` as Pylance, so it's a way
    to get Pyright diagnostics in CLI / AI checks where the VS Code
    extension isn't accessible. 
    Not wired into Neovim — it duplicates ty's coverage.
-   `mypy` — typing: strict mode, slower, second opinion; CLI
-   `pylint` — adds a few deeper type checks, CLI only.

## Tool use per environment

VS Code runs the same setup on host and in the container, since the
Pylance extension bundles its own Node runtime. Neovim doesn't run a
Pyright-family checker; ty alone covers the type-check role there.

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
    the dev group — first run lands ~270 MB into the uv cache,
    subsequent runs are cached.

    ```bash
    uv run --with basedpyright basedpyright src/
    ```

-   Neovim (host)
    -   ruff → ruff → ty
    -   Primary editor
    -   Format / lint: Ruff LSP (`ruff server`)
    -   Type check: ty
    -   Tool installs managed by Mason

-   VS Code (container)
    -   ruff → ruff → Pylance

    -   Primary all-included editor
    -   Format / lint: Ruff via the official Ruff VS Code extension,
    -   Type check: Pylance 
    -   Extensions: Python, Pylance, Ruff.
        Bundles its own Node runtime inside the extension, so it
        works in the container even though the container has no
        system Node. 

-   Neovim (container Docker)
    -   Deliberately minimal
    -   Config linked from /workspace-util when needed
-   VS Code (host)
    -   Same as container, 
    -   Ruff behaves identically to the container

## Configuration files

All Python tool configs live at the repo root:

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
-   `.vscode/settings.json`
    -   editor wiring: interpreter path, default formatter
    -   `python.analysis.typeCheckingMode` is commented out;
        `pyrightconfig.json` is the source of truth
-   `pylintrc`
    -   `pylint` settings (legacy, CLI only)
-   `mypy.ini`
    -   strict settings
    -   Per-package overrides for untyped third-party packages

