# Firmware-to-host JSON protocol over USB CDC

This directory is the `tlt-protocol` Python package — schemas, invariants,
and a single source of truth for `data_format_version`.
The JSON streamed over USB CDC serial from the tester device firmware
to the computer USB host validates against the schemas in `src/tlt_protocol/`,
which are the contract.

The host parser validates against this,
but the firmware emitters are still manually crafted.

## Messages

Six message types, listed in the order they arrive on the wire.
Each has its own schema in `messages/`; the schema descriptions there
carry field-level detail. Bullets here are the at-a-glance roster of
what each message is for.

-   **`board_boot`** — Boot-time greeting from the firmware, emitted
    once when USB CDC comes up. Carries `tester_board` (hardware) and
    `product` (project identifier). Catching it depends on a listener
    being attached before the device finishes bring-up; a listener that
    abandons a port that isn't yet up, or that connects later in the
    session, won't see it. Treat it as a session-start identifier for
    connect-and-wait listeners, not a guaranteed per-run marker.

-   **`pre_start`** — Per-run marker before each test. Two shapes on
    the wire, both carrying the full envelope:

    -   *Firmware-emitted (envelope only).* Marks the run boundary and
        gives the host a hook to finish any latency-affecting work
        (open the log, sample host context, start CPU% measurement)
        before `start` arrives. Emitted explicitly as a placeholder
        for host replacement.
    -   *Host-replaced.* In serial mode the host swaps the firmware
        doc for one that adds `host_static`, `user_input`, and
        `host_dynamic` capture provenance. The host preserves the
        firmware's `device_message_us` and stamps its own
        `data_format_version`.

-   **`start`** — Test-run metadata. Pattern name, A and B baseline
    brightness samples with their derived min/max separations, tester
    board name, and monitor refresh-rate assumption. Emitted once
    after the baseline sweep, before the first `ab`.

-   **`ab`** — One timed A to B brightness transition. HID press,
    press-ack, release, and release-ack timings; per-sample
    brightness, MAD, and time-since-press arrays; and the measured
    `latency_ms` for the transition. Emitted once per transition
    during the run.

-   **`end`** — Run summary. Structured `latencies` array, histogram
    `bin_counts`, and the human-readable `min_median_max` and
    `histogram` strings. Emitted once after the final `ab`.

-   **`post_end`** — Per-run marker after each test. Two shapes on the
    wire, both carrying the full envelope:

    -   *Firmware-emitted (envelope only).* Marks the end of the run.
        Emitted explicitly as a placeholder for host replacement.
    -   *Host-replaced.* In serial mode the host swaps the firmware
        doc for one that adds `cpu_percent_during`. The host preserves
        the firmware's `device_message_us` and stamps its own
        `data_format_version`.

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
    (for example, `ab.time_ms_samples` increments by one each step). The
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
-   Property names use `snake_case` to mirror Python data consumption.
-   `tester_board` and `pattern` are user-extensible strings, not enums.
-   `end.min_median_max` and `end.histogram` stay as human-readable summary strings.
    The structured arrays next to them (`latencies`, `bin_counts`)
    are the machine-readable form.
-   The `hardware_metrics` debugging message is out of scope for this schema.
    `hardware_metrics` is emitted over the hardware debug UART, not USB CDC,
    so the host's JSON stream never sees it.

## Microsecond counters

`device_message_us` and `ab.hid_press_que_timestamp_us` are
microsecond timestamps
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
schemas, discriminated by `type` const) is in place; both test
modules also run every doc through it, so a new message schema
added without updating the `oneOf` list will fail the example
check.

## How to run

The validation tests live under `tlt_protocol/tests/` and run as
part of the project's pytest suite:

```bash
uv run --group dev pytest tlt_protocol/tests/
```

`test_capture.py` reads `/workspace-notes/tlt_protocol/captures/`
by default; set `TLT_CAPTURES_DIR=/some/other/path` to override,
or omit the dir entirely and the module skips cleanly.

Both modules pass against the current captures.
