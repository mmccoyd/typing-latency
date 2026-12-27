# Python host utility

Package `typing-latency` in `src/typing_latency/`.
Reads the microcontroller's JSON serial stream, logs it, and produces Altair graphs.

## Key modules

| Module | Purpose |
|---|---|
| `cli/` | Typer CLI (`__init__.py`) + `StatusUI` console output (`status.py`). See `cli/README.md` |
| `process_stream.py` | `StreamProcessor` — dispatches JSON docs, manages log/graph lifecycle |
| `trial.py` | `Trial` parses each doc of one test run into the `data/` records and series |
| `context.py` | `User` input dictionary; `host_static_data()`, `host_dynamic_data()` |
| `config.py` | Parameters for collection and graphing |
| `graph/main.py` | `create_chart(trial, short=…)` composes all sub-charts |
| `data/` | One record per message (`Start`, `Ab`, …), the series `Brightness` and `HidTimes`, and the views `Latency` and `RefreshPeriods`. See its `__init__.py` |

## Tech stack

- **Language**: Python 3.14+
- **Package manager**: `uv` (build backend: `uv_build`)
- **CLI**: `typer` — entry point is the `tlt-graph` script
- **Serial**: `pyserial-asyncio` (async reads), `pyserial` (port listing)
- **JSON streaming**: `ijson` (handles concatenated/newline-delimited docs)
- **Data**: `pyarrow`
- **Graphing**: `altair` 6+, exported via `vl-convert-python`
- **Host context**: `psutil`, `py-cpuinfo` (added to logs during serial mode)

## Commands

```bash
# Run from project root
uv run tlt-graph list                       # List serial ports
uv run tlt-graph serial /dev/ttyACM1        # Monitor serial, log and graph each test
uv run tlt-graph serial /dev/ttyACM1 --live  # Also update graph every 5 AB docs
uv run tlt-graph serial /dev/ttyACM1 --short # Shorter graph, no que/ack chart
uv run tlt-graph file path/to/log.json         # Graph a saved log file
uv run tlt-graph file path/to/log.json --short # The same, as a short graph

# Development (require --group dev)
uv run --group dev ruff check src/      # Lint
uv run --group dev ruff format src/     # Format
uv run --group dev ty check src/        # Type check (fast, Rust-based)
uv run --group dev mypy src/            # Type check (strict, second opinion)
uv run --group dev pytest               # Run tests
```

## Code style

- **Formatter/linter**: Ruff (line length 80, single quotes); config in `pyproject.toml`
- **Type checking**: `ty` (Astral, Rust-based, fast) + `mypy` (strict mode, `mypy.ini`)
  - `ty` and `mypy` are the CLI tools; they catch different things — run both
  - VSCode uses Pylance (pyright-based) for inline checking;
    pyright can be run in the `tl-codev` container,
    but isn't installed there by default.
- **All public functions need type annotations** (Ruff ANN rules enforced)
- **No `print()` in production code** — use logging (Ruff T20 enforced)
- **Pathlib preferred** over `os.path` (Ruff PTH enforced)
- **Docstrings required** on all public symbols (Ruff D rules)
