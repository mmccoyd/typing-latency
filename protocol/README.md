# Firmware to host JSON protocol

This directory defines the JSON protocol the firmware streams to the host
over USB CDC serial.
The schemas here are the contract;
both the firmware emitters and the host parser validate against them.

## Layout

-   `common.schema.json` — shared `$defs`,
    in particular the envelope (`type`, `data_format_version`, `device_message_us`)
    that every firmware-emitted message carries.
-   `messages/*.schema.json` — one file per message type.
    Each message references `common.schema.json` for the envelope
    and adds its own required properties.
-   `examples/*.example.json` — one minimal valid example per message type.
    Examples validate against their schema and serve as the quickest way
    to read what a message looks like.
-   `captures/*.json` — raw concatenated-JSON streams from real test runs.
    Used as the inventory source and as drift tests for the firmware emitters.
    Captures aren't hand-edited; regenerate by running a test.
-   `tests/validate_*.py` — scripts that validate examples and captures
    against the schemas.

## Versioning

`data_format_version` is semver:

-   Major bump on field renames, removals, or type changes.
-   Minor bump on new fields or new message types.
-   Patch bump on documentation-only changes.

The version is in pre-release (`0.x.y`);
shape changes during this phase happen *within* `0.1.0`
rather than bumping minor.
The first non-pre-release bump comes at the first public tagged release.

## Locked decisions

These were locked when the schema-first migration started.
Subsequent changes should update both the schema and this list.

-   `data_format_version` lives on the **envelope**, not just on `start`,
    so every doc is self-describing.
-   Message-type names use `snake_case`.
    Existing names with spaces (`queuing test`, `board boot`, `hardware metrics`)
    move to `queuing_test`, `board_boot`, `hardware_metrics`
    when their schemas are written.
-   `device_message_μs` is renamed to `device_message_us` for ASCII portability.
    The field's meaning is unchanged.
-   `tester_board` and `pattern` are user-extensible strings, not enums.
-   `end.min_median_max` and `end.histogram` stay as human-readable summary strings.
    The structured arrays next to them (`latencies`, `bin_counts`)
    are the machine-readable form.

## Status

All six in-scope message types have schemas, examples, and clean
validation against captures:

-   [x] `ab`
-   [x] `start`
-   [x] `end`
-   [x] `pre_start`
-   [x] `post_end`
-   [x] `board_boot`

A top-level `stream.schema.json` (`oneOf` over the six message
schemas, discriminated by `type` const) is in place; both
validation scripts also run every doc through it, so a new
message schema added without updating the `oneOf` list will fail
the example check.

Remaining work:

-   [ ] Promote `validate_*.py` to pytest tests so CI gates against drift.

`hardware_metrics` and `queuing_test` are out of scope for this migration.
`hardware_metrics` is emitted over the hardware debug UART, not USB CDC,
so the host's JSON stream never sees it.
`queuing_test` has no firmware emitter and the dormant host reference
was removed.

## How to run

Once `jsonschema` is in the locked dev group (after a devcontainer rebuild):

```bash
uv run --group dev python3 protocol/tests/validate_examples.py
uv run --group dev python3 protocol/tests/validate_capture.py
```

Until then, the scripts also run with an ephemeral env:

```bash
uv run --with jsonschema --with referencing \
    python3 protocol/tests/validate_examples.py
```

Both scripts return zero failures against the current captures.