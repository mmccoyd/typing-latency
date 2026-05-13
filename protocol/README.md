# Firmware-to-host JSON protocol over USB CDC

This directory defines the JSON protocol used to stream over USB CDC serial
from the tester device firmware
to the computer USB host.
The schemas here are the contract.

Both the firmware emitters and the host parser
aspire to validate against this,
but neither validates during normal operation yet.
Validation today is dev-time via the scripts in tests/.

## File layout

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
-   `captures/*.json` — raw concatenated-JSON streams from real test runs.
    Used as the inventory source and as drift tests for emitters in the firmware.
    Captures aren't hand-edited; regenerate by running a test.
-   `tests/validate_*.py` — scripts that validate examples and captures
    against the schemas.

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
uv run --group dev python3 protocol/tests/validate_examples.py
uv run --group dev python3 protocol/tests/validate_capture.py
```

Both scripts return zero failures against the current captures.
