# `cli/` — `typer` entry point and console status UI

This package wires the `tlt-graph` command and owns the interactive
console output for one host-utility session. User-facing usage docs
live in the parent `README.md`; this file is dev-facing reference.

## Modules

-   `__init__.py` — the `typer` app. Exposes three commands: `serial
    <port>`, `file <path>`, and `list`. Sets up the project logger
    with a `RichHandler` bound to standard error so warnings and errors
    don't fight the status UI on standard output. Each command constructs a
    `StatusUI` and hands it to `StreamProcessor`.
-   `status.py` — `StatusUI` class. Owns one standard output `Console`,
    manages a single in-place region that flips between two modes:
    -   A Live trial line that updates as `pre_start`, `start`, and
        `ab` docs arrive,
    -   A static (non-animated) waiting line between trials.

    Plus framed error panels for serial failures and protocol
    validation errors.

## Console channels

The session has two independent console channels:

-   **Standard output** — status UI. Trial lines, header, panels. Owned by
    `StatusUI`'s `Console(highlight=False)`. Rich's auto-coloring of
    numbers and paths is turned off, so the only styling is deliberate
    `[dim]` muting of supporting fields.
-   **Standard error** — logger. Configured at module import via
    `RichHandler` with its own standard error `Console`. Project code keeps
    calling `logger.warning(...)` and `logger.error(...)` as before;
    the handler routes them through rich for consistent visuals.

Keeping the two channels independent means redirecting one (such as
`tlt-graph serial /dev/ttyACM1 2> errors.log`) won't muddy the other.

## Lifecycle

`StreamProcessor` calls `StatusUI` methods at well-defined hook
points, all at the **end** of the processing step they reflect.
The signal is "this step completed successfully", never in-flight
intent.

1.  `session_start(port, user)` — five-line header plus the initial
    waiting Live.
2.  `trial_begin()` — close the waiting Live, open a fresh trial
    Live showing `test  N`.
3.  `trial_baseline_done()` — append `· baseline` once the `start`
    doc lands.
4.  `trial_ab(last_ms)` — append `·  NN ABs · last NNN ms`. The AB
    count replaces the baseline marker on the first `ab`, since one
    supersedes the other.
5.  `trial_commit(min, median, max, stem)` — lock the trial line
    with final stats (`·  NN ABs ·  NN |  NN |  NN ms · <stem>`),
    then open a waiting Live for the next trial.
6.  `session_end()` — tear down whatever in-place region is
    current.

The error sinks (`not_json`, `protocol_error`, `serial_lost`,
`serial_open_failed`) stop the active Live before printing a framed
panel, so the panel doesn't fight the in-place region.

## Formatting choices

-   **Width-stable fields.** AB count is right-aligned to two
    characters and latency values to three, so the live line doesn't
    reflow when digits grow.
-   **Dim for supporting data, normal-bright for measurement.** Test
    number, AB count, file stem, the report-key explainer, and the
    waiting line all render with `[dim]` (SGR 2, faint). Latency
    readings stay at normal brightness so the eye lands on the actual
    data.
-   **`highlight=False`** on the `Console`. Rich's default
    highlighter colors numbers cyan, which would fight the dim/normal
    distinction. Turned off, so the only styling is what's marked up
    explicitly.
-   **No spinner on the waiting line.** A static Live with
    `transient=True` — no animation, and the placeholder disappears
    cleanly when the next trial's Live takes over.

## Non-TTY behavior

When standard output isn't a terminal (CI, `subprocess.run(capture_output=
True)`, piping to a file), rich's `Live` and `Console` skip the
in-place repaints. Only the final form of each trial line is
emitted, and ANSI escapes are stripped. The existing CLI tests rely
on this.
