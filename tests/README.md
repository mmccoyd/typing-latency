# Tests for the host utility

These are the pytest tests for `typing_latency`, the host graphing and
logging utility in `src/`, in two kinds: end-to-end CLI tests and unit tests.
The protocol package's own tests are in `tlt_protocol/tests/`, and the same
`pytest` run collects both, as `testpaths` in `pyproject.toml` sets.
Status: rough draft.

## Running

From the repo root:

```bash
uv run --group dev pytest
```

Coverage is on by default and prints a report after the results.
Add `--no-cov` to skip it, for example when running a single file
or under a debugger.
Tool setup is in `TOOLING_PYTHON.md`.

## Layout

-   `test_cli_*.py`: end-to-end tests of the `tlt-graph` CLI.
    Each one runs the installed command as a subprocess,
    in a temporary directory,
    and checks what it produces: an image, an exit code, or an error message.
    They test what a user sees,
    but coverage doesn't follow the subprocess,
    so the lines only they reach show as missed.
-   `unit/`: in-process tests that import `typing_latency`
    and call its functions and classes directly.
    Most of the coverage figure comes from these.
-   `data/`: input files for the tests.
    Each sample has a folder with a `README.md` on how it was made,
    such as `data/simple_log/`.

## Adding a test

Write a unit test when the behavior can be reached by calling the code:
it's faster, and it shows up in coverage.
Write a CLI test when the behavior is the command's own,
such as its exit status, its output files, or its argument handling.
