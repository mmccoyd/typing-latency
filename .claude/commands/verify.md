---
description: "Run the project's fast validation chain — schemas vs examples, file-to-image flow, ruff, ty, mypy. ~5 s. Designed for pre-commit verification and ad-hoc checking."
---

Run the project's fast validation chain on the current working tree.

## What it runs

Independent checks — kick them off in parallel via separate Bash
calls in a single message:

```bash
uv run --group dev pytest tlt_protocol/tests/test_examples.py
uv run --group dev pytest tests/test_cli_file_to_image.py
uv run --group dev ruff check src/ tlt_protocol/src/
uv run --group dev ty check src/ tlt_protocol/src/
uv run --group dev mypy src/ tlt_protocol/src/
```

Together these cost roughly 5–10 seconds. They cover the surfaces
that have actually broken across recent protocol churn: schemas
drifting from examples, host code drifting from schemas, fixtures
drifting from either, and ordinary Python regressions.

## What it intentionally skips

-   `tlt_protocol/tests/test_capture.py` — validates against
    captures in `/workspace-notes/tlt_protocol/captures/`. Those
    are recorded artifacts produced on the device; they lag
    protocol changes until re-recorded and aren't part of the
    pre-commit gate. Surface their state separately when relevant.
-   The full `pytest` suite — slower and pulls in environment
    quirks that don't reflect on the staged change. Run
    `uv run --group dev pytest` directly when a full sweep is
    needed.

## Output

Run all checks. After they finish, report one line per check
(`pytest examples: pass`, `ruff: 2 warnings`, and so on). On any
failure, also surface the first error from each failing check so
the next action is obvious. Do not auto-fix.
