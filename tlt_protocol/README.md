# tlt-protocol

Firmware-to-host JSON protocol for the
[Typing Latency Tester](https://typing-latency.readthedocs.io/).

This defines the concatenated JSON interface between the
Typing Latency Tester
microcontroller
and the computer it's sending result data to.
Generally the microcontroller creates the JSON and
sends it over USB CDC to the host,
where the tester's
[graph utility](https://pypi.org/project/typing-latency/)
processes it,
though the graph utility adds some user and host information.

The protocol is structured as this separate Python package, `tlt-protocol`,
with schemas, invariants,
and a single source of truth for `data_format_version`.

It's principally used by the tester's graph utility,
whose install pulls in this package as a dependency.
Install it directly only to validate tester JSON in other tooling.

The host parser validates against this,
but the firmware emitters are still manually crafted.

## Failures

If a required property has no valid data, it's set to null.
An array is never null; an entry in it with no data is.
An optional property `<name>_fail_reason` explains the null
and can also report failures short of needing the null.
The protocol allows robust partial reporting under failure,
but it doesn't require it:
the producer or consumer can still bail early on failures.

## Common message envelope

Each message has these fields:

-   `type`: The message type as below.
-   `data_format_version`: The protocol format version.
-   `device_message_us`: The message time.

## Messages

There are six message types, listed in the order they arrive on the wire.
Each has its own schema in `messages/`; the schema descriptions there
carry field-level detail. Bullets here are the at-a-glance roster of
what each message is for.

-   **`board_boot`** — Boot-time greeting from the firmware, emitted
    once when USB CDC comes up.
    Carries `product` (project identifier), `tester_board` (hardware),
    and `firmware_version`.
    Catching it depends on a listener being attached before the device
    finishes bring-up; a listener that abandons a port that isn't yet up,
    or that connects later in the session, won't see it.
    Meant to signal the hardware is awake for connect-and-wait listeners,
    not as a guaranteed per-run marker.

-   **`pre_start`** — Per-run marker before each test. Two shapes on
    the wire:

    -   *Firmware-emitted.* Marks the run boundary and
        gives the host a hook to finish any latency-affecting work
        (open the log, sample host context, start CPU% measurement)
        before the tester starts latency measurements.
        The test-start device uptime, `device_test_start_ms`,
        serves as a lightweight test ID.
        Emitted explicitly as a placeholder for host replacement.
    -   *Host-replaced.* In serial mode the host swaps the firmware
        doc for one that adds `host_static`, `user_input`, and
        `host_dynamic` capture provenance. The host preserves the
        firmware's `device_test_start_ms` and `device_message_us`,
        and stamps its own `data_format_version`.

-   **`start`** — Test-run metadata and the `A` and `B` brightness baseline.
    Emitted once after the baseline sweep, before the first `ab`.

    -   Required
        -   Context of the test
            -   `pattern`
            -   `tester_board`
            -   `firmware_version`.
        -   Monitor refresh assumption
            -   `monitor_rate_selected_hz`
            -   `monitor_period_start_us`.

        -   Baseline brightness per sample,
            with the screen held at `A` and at `B`.

            An entry is null if there's no brightness for that sample.
            The arrays always have at least one entry.
            With no brightness at all, an array is `[null]`,
            and `bright_fail_reason` says why.

            -   `bright_a_base_mean`
            -   `bright_b_base_mean`.

            The two are the same length unless there's a `bright_fail_reason`.

        -   Range of each baseline's subsamples,
            or null if that baseline has no brightness.
            -   `bright_a_base_range`
            -   `bright_b_base_range`.
        -   `B` goal line from the two ranges,
            or null if a range is null or the ranges overlap.
            -   `bright_b_goal`
            -   `bright_b_goal_subsample`.
        -   Subsample units, for reading the goal and the `ab` subsamples
            -   `subsample_scale`
            -   `subsamples_per_ms`.

    -   Optional
        -   Failure reasons, present only on failure
            -   `bright_fail_reason`:
                `lapped`, `overflowed`, `stalled`
            -   `goal_fail_reason`:
                `sampling_failed`, `low_separation`.

            A `sampling_failed` always comes with a `bright_fail_reason`.
            A `low_separation` can come with a goal that isn't null:
            the ranges are apart, but too close to time against.

            A goal failure can end the run, with no `ab` or `end` after it.

-   **`ab`** — One timed A to B brightness transition.
    Emitted once per transition during the run.

    -   Required
        -   Context of the press
            -   `pass`
            -   `subinterval`
            -   `id`
            -   `press_delay_end_us`.
        -   HID times of the first keypress
            -   `hid_press_que_from_refresh_us`
            -   `hid_press_que_us`
            -   `hid_press_ack_from_press_us`
            -   `hid_press_ack_frame`
            -   `hid_release_que_from_press_us`
            -   `hid_release_ack_from_press_us`.

        -   Brightness per sample over time in matching arrays.

            The sample time, `bright_ms`, always has a value.
            The other three values for that sample are null
            if there are no brightness values for the sample.

            The arrays always have at least one entry.
            With no brightness at all, `bright_ms` is `[0]`,
            the other three are `[null]`,
            and `bright_fail_reason` says why.

            -   `bright_mean`
            -   `bright_median`
            -   `bright_mad`
            -   `bright_ms` since press.

        -   Latency from the brightness.

            -   `latency_ms`.

            This can have one of three sources.

            -   A real crossing sets the latency from the
                interpolated crossing.
            -   A `never_crossed` failure sets the latency to
                the last sample's time,
                to guard against ignoring long latencies.
            -   Other latency failures set the latency to null.

    -   Optional
        -   Brightness subsample mean.
            Its entries go null a ms at a time, matching the nulls in
            the per-sample arrays.
            -   `bright_subsample_mean`
        -   Crossing from the brightness.
            Not included if there's a `latency_fail_reason`.
            -   `cross_from_press_us`.
        -   Failure reasons, present only on failure
            -   `bright_fail_reason`:
                `lapped`, `overflowed`, `stalled`
            -   `latency_fail_reason`:
                `no_goal`, `met_at_start`, `sampling_failed`,
                `never_crossed`.

            A `sampling_failed` always comes with a `bright_fail_reason`.
            The reverse isn't required:
            brightness can fail after the crossing is confirmed,
            or briefly before it, and still leave a good latency.

            A `no_goal` follows a `start` whose `bright_b_goal` is null,
            from a producer that kept sampling without a goal.

-   **`end`** — Run summary.
    Emitted once after the final `ab`.

    -   Required
        -   Latency result for each transition,
            or null for each transition that derived no latency.
            A `never_crossed` transition's entry is still its `ab.latency_ms`,
            not null, so the histogram and range count it.
            -   `latencies_ms`
        -   Latency histogram.
            All zeros if no latencies were derived.
            -   `bin_counts`
        -   Human-readable strings
            or null if no latencies were derived.
            -   `min_median_max`
            -   `histogram`
        -   Monitor period and source
            -   `monitor_period_final_us`
            -   `monitor_period_final_source`.
    -   Optional
        -   Failure reasons, present only on failure
            -   `latency_fail_reason`
                present when any transition failed,
                so whenever an entry of `latencies_ms` is null:
                the `ab.latency_fail_reason` they share, or `multiple`.
                With no null entry, it can only be `never_crossed`.
        -   Monitor interval fit
            -   `observed_refresh_period_us`
            -   `observed_refresh_resid_us`
            -   `observed_refresh_frames`
            -   `observed_refresh_crossings`.

-   **`post_end`** — Per-run marker after each test. Two shapes on the
    wire:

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
themselves stay reachable as plain files for any non-Python consumer.

Inside `src/tlt_protocol/`:

-   `__init__.py` — public surface. Re-exports `SCHEMA_DIR`,
    `DATA_FORMAT_VERSION`, `StreamValidator`, and `build_stream_validator`
    so callers import from the top-level package.
-   `_meta.py` — holds `SCHEMA_DIR` (a `Traversable` rooted at the
    package) and `DATA_FORMAT_VERSION` (the canonical wire-version
    string the host stamps and compares against). Split out from
    `__init__.py` to avoid a circular import through `validation.py`.
-   `validation.py` — `StreamValidator` and `build_stream_validator`,
    the shared per-type + invariants + stream `oneOf` pipeline used by
    the host parser and the test modules.
-   `common.schema.json` — shared `$defs`, in particular the envelope
    that every firmware-emitted message carries and the shared `tester_board`.
-   `messages/*.schema.json` — one file per message type.
    Messages add their own required properties to the `common.schema.json`
    envelope.
-   `stream.schema.json` — top-level `oneOf` over the six message schemas,
    discriminated by the `type` const. Validates any single doc on the wire.
-   `examples/*.example.json` — minimal valid examples of each message type,
    including failed `ab` transitions.
    Examples validate against their schema and serve as the quickest way
    to read what a message looks like.
-   `invariants.py` — cross-field rules that schemas can't express
    (for example, `ab.bright_ms` increments by one each step).
    `StreamValidator.validate` runs these after schema validation.
-   `py.typed` — PEP 561 marker, so type checkers treat the installed
    package as typed.

Outside the package:

-   `tests/test_examples.py` and `tests/test_capture.py` — pytest
    modules that validate the shipped examples and any captures on
    disk against the schemas.
-   `pyproject.toml` — declares the package as a member of the repo's
    `uv` workspace.

Live capture files
(raw concatenated-JSON streams from real test runs)
are in the user documentation for the Typing Latency Tester
(in `docs/source/_static/examples/`).
The `TLT_CAPTURES_DIR` environment variable points `test_capture.py`
at a second location that can be used for local tests.

## Versioning

`data_format_version` is SemVer, but we're still at pre 1.0 `0.x.y` versions.

-   Minor bump, while at `0.x`,
    on new message types, new fields, and
    field renames, removals, or type changes.
-   Patch bump on documentation-only changes.
-   A prerelease suffix, such as `0.2.0-alpha.1`,
    while a new shape is still in development.

`firmware_version` tracks firmware changes, independent of protocol
changes.

## Design choices

-   `data_format_version` lives on the **envelope**, not just on `start`,
    so every doc is self-describing.
-   Date times are ISO 8601 extended, to the second,
    such as `2026-12-08T07:39:58`.
    They're local time without a time zone, as a privacy measure and as
    needing to compare them across time zones is unlikely.
-   `device_test_start_ms` in `pre_start` is a lightweight test ID
    to order tests and match them to the UART log,
    suitable only within one device and boot.
-   `firmware_version` appears in `board_boot` and `start`,
    as often clients attach after the `board_boot`.
-   Message-type names use `snake_case`.
-   Property names use `snake_case` to mirror Python naming.
-   `tester_board` and `pattern` are user-extensible strings, not enums.
-   `end.min_median_max` and `end.histogram` stay as human-readable
    summary strings.
    The structured arrays next to them (`latencies_ms`, `bin_counts`)
    are the machine-readable form.
-   The `hardware metrics` debugging message is out of scope for this schema.
    It's emitted over the hardware debug UART, not USB CDC,
    so the host's JSON stream never sees it.
-   `adc_raw` is omitted from the protocol
    because it's a development or debugging tool only.
-   In the `hid_` fields, queue is abbreviated `que`, to match `ack`.

## Microsecond counters

`device_message_us` and `ab.hid_press_que_us` are
microsecond timestamps
from the firmware's `board.micros()` clock,
zeroed at device boot.
The clock is 64-bit, and the firmware emits it whole,
so the values rise monotonically across any realistic uptime.
Read them as an offset from boot, not as a wall clock.

Store them in a 64-bit integer type.
They pass 2^32 after roughly 71 minutes of device uptime
(2^32 μs ≈ 4295 s), which a 32-bit column truncates silently.

The raw timestamps are more a record of data provenance
than an input to the core computation.
The firmware measures each latency on the device,
press to brightness, and reports it as `ab.latency_ms`.

## How to test against the schema

The validation tests live under `tlt_protocol/tests/` and run as
part of the project's pytest suite:

```bash
uv run --group dev pytest tlt_protocol/tests/
```

`test_capture.py` defaults to the maintainer's notes mount;
set `TLT_CAPTURES_DIR=/some/other/path` to point it elsewhere,
or omit the directory entirely and that source skips cleanly.
The doc example streams under `docs/source/_static` ship in the repo,
so they validate everywhere with no mount at all.
