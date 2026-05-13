# Firmware-to-host JSON protocol over USB CDC

This directory is the `tlt-protocol` Python package — schemas, invariants,
and a single source of truth for `data_format_version`.
The JSON streamed over USB CDC serial from the tester device firmware
to the computer USB host validates against the schemas in `src/tlt_protocol/`,
which are the contract.

Both the firmware emitters and the host parser
aspire to validate against this,
but neither validates during normal operation yet.
Validation today is dev-time via the scripts in `tests/`.

## File layout

The schemas, examples, and invariants ship as a Python package so the
host and any future Python consumers reach them through
`importlib.resources` rather than hardcoded paths. The JSON files
themselves stay reachable as plain files for Rust and any other
non-Python consumer.

Inside `src/tlt_protocol/`:

-   `__init__.py` — exposes `SCHEMA_DIR` (a `Traversable` rooted at the
    package) and `DATA_FORMAT_VERSION` (the canonical wire-version
    string the host stamps and compares against).
-   `common.schema.json` — shared `$defs`,
    in particular the envelope (`type`, `data_format_version`, `device_message_us`)
    that every firmware-emitted message carries and the shared `tester_board`.
-   `messages/*.schema.json` — one file per message type.
    Messages add their own required properties to the `common.schema.json`
    envelope.
-   `stream.schema.json` — top-level `oneOf` over the six message schemas,
    discriminated by the `type` const. Validates any single doc on the wire.
-   `examples/*.example.json` — one minimal valid example per message type.
    Examples validate against their schema and serve as the quickest way
    to read what a message looks like.
-   `invariants.py` — cross-field rules that schemas can't express
    (for example, `ab.time_ms` increments by one each step). The
    validate scripts run these after schema validation.

Outside the package:

-   `tests/validate_*.py` — scripts that validate examples and captures
    against the schemas.
-   `pyproject.toml` — declares the package as a member of the repo's
    uv workspace.

Captures (raw concatenated-JSON streams from real test runs) live in
the maintainer's notes repo at `/workspace-notes/tlt_protocol/captures/`
rather than in this repo. The grapher deliberately stays shy of heavy
PII — no hostname, username, or IPs — but the host fingerprint it does
collect (CPU model in `cpu_brand_raw`, memory size) is enough that
captures are kept as dev-only fixtures rather than published artifacts.
Pass `--captures-dir` to `validate_capture.py` to point at a different
location, or set the `TLT_CAPTURES_DIR` environment variable.

## Versioning

`data_format_version` is semver:

-   Major bump on field renames, removals, or type changes.
-   Minor bump on new fields or new message types.
-   Patch bump on documentation-only changes.

The version is in prerelease (`0.x.y`);
shape changes during this phase happen *within* `0.1.0`
rather than bumping minor.
The first non-prerelease bump comes at the first public tagged release.

## Locked decisions

These prior decisions drive the schema shape.
Subsequent changes should update both the schema and this list.

-   `data_format_version` lives on the **envelope**, not just on `start`,
    so every doc is self-describing.
-   Message-type names use `snake_case`.
-   `tester_board` and `pattern` are user-extensible strings, not enums.
-   `end.min_median_max` and `end.histogram` stay as human-readable summary strings.
    The structured arrays next to them (`latencies`, `bin_counts`)
    are the machine-readable form.
-   The `hardware_metrics` debugging message is out of scope for this schema.
    `hardware_metrics` is emitted over the hardware debug UART, not USB CDC,
    so the host's JSON stream never sees it.

## Microsecond counters

`device_message_us` and `ab.press_us` are microsecond timestamps
from the firmware's `board.micros()` clock,
zeroed at device boot.
On current RP2040 and RP2350 targets
the underlying Arduino `micros()` counter is `uint32_t`,
so the value wraps to zero after roughly 71 minutes
(2^32 µs ≈ 4295 s).
Treat the field as a monotonic offset that may wrap,
not as a linear time.
The note lives here, not in the schema descriptions,
since the wrap interval is a property of the firmware target
rather than of the protocol contract.
The latency time deltas needed are from press to brightness,
and the firmware handles one timer wrap during that.
Passing the raw microsecond timestamp to the host is more
documentation of the data provenance than for the core
computation.
If press to brightness reaches 71 minutes,
there are likely larger issues at play.

## Status

All six in-scope message types have schemas, examples, and clean
validation against captures:

-   [x] `board_boot`
-   [x] `pre_start`
-   [x] `start`
-   [x] `ab`
-   [x] `end`
-   [x] `post_end`

A top-level `stream.schema.json` (`oneOf` over the six message
schemas, discriminated by `type` const) is in place; both
validation scripts also run every doc through it, so a new
message schema added without updating the `oneOf` list will fail
the example check.

Remaining work:

-   [ ] Promote `validate_*.py` to pytest tests so CI gates against drift.

## How to run

```bash
uv run --group dev python3 tlt_protocol/tests/validate_examples.py
uv run --group dev python3 tlt_protocol/tests/validate_capture.py
```

`validate_capture.py` reads `/workspace-notes/tlt_protocol/captures/`
by default; pass `--captures-dir /some/other/path` or set
`TLT_CAPTURES_DIR` to override.

Both scripts return zero failures against the current captures.
