# Local type stubs

**Scope:** what lives in this directory and how to extend it
when a new third-party API turns up in source.

## Why this exists

Some third-party packages ship partial or no type information.
Without local stubs,
strict type checking against `src/typing_latency/`
reports `reportUnknown*` and `unresolved-attribute` noise
that masks real issues.
This directory holds minimal `.pyi` files
that describe just the surface this project actually uses,
not the full upstream API.

## What's covered

-   `pyarrow/` — minimal stub for `pyarrow` and `pyarrow.compute`.
    Covers the types, functions, and methods that
    `src/typing_latency/` calls today, and nothing else.
-   `serial_asyncio.pyi` — single function: `open_serial_connection`,
    typed for the `url` and `baudrate` keyword call shape used in
    `process_stream.py`.

## How the stubs are wired

Each type checker finds this directory through a different setting:

-   **basedpyright / pyright / Pylance:** `typings/` is the default
    `stubPath`, so `pyrightconfig.json` needs no entry.
-   **mypy:** `mypy.ini` sets `mypy_path = typings`.
    The `[mypy-pyarrow]` and `[mypy-pyarrow.*]` ignore blocks stay,
    so an import of an unstubbed pyarrow submodule
    (for example, a future `pyarrow.parquet`)
    falls back to `Any` instead of failing the build.
-   **ty:** `pyproject.toml` sets
    `[tool.ty.environment] extra-paths = ["./typings"]`.
    ty has no `ignore_missing_imports` equivalent,
    so an unstubbed submodule import will surface as `unresolved-import`
    until it's added here or suppressed inline.

## Extending the stubs

The stubs are intentionally partial.
When a new pyarrow call (or any newly stubbed package)
appears in source, you'll see one of these:

-   `reportAttributeAccessIssue` (basedpyright/Pylance)
-   `unresolved-attribute` or `unresolved-import` (ty)
-   `attr-defined` (mypy, when the symbol's submodule is stubbed)

When that happens:

1.  Look up the real signature in the upstream package's source
    or its published API docs.
2.  Add a minimal entry to the relevant `.pyi` —
    just the call shape this project uses,
    using `Any` or `object` where precise types
    don't add value to the local source.
3.  Re-run the type checkers from the project root:

    ```bash
    uv run --group dev mypy src/
    uv run --group dev ty check src/
    ```

    For a strict basedpyright check (the most demanding of the three),
    run `python-check-strict.sh`, which uses the committed
    `pyrightconfig.strict.json` at the repo root and filters
    `reportUnknown*` noise. The strict config is paired with the
    standard-mode `pyrightconfig.json` (the VSCode / Pylance default).

The goal isn't completeness —
it's that every symbol `src/typing_latency/` touches
has a typed signature here.

## Conventions

-   Use `Any` or `object` freely
    when a precise type would require modelling
    a large slice of the upstream API for no local benefit.
-   Prefer overloads only when source uses meaningfully different call shapes
    (for example, `Table.from_arrays(arrays, names=...)`
    versus `Table.from_arrays(arrays, schema=...)`).
-   Don't add symbols speculatively.
    If source doesn't call it, don't stub it —
    the type checkers will tell you when it's needed.
