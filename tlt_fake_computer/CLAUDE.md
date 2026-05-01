# Fake computer—agent notes

A small RP2350 firmware that simulates a computer and display
so the Typing Latency Tester has something to test against.
`README.md` is the spec, `DEV_PHASES.md` is the phasing plan,
`docs/` has supporting notes,
and `dev_log/` records the *why* behind decisions and pivots
that aren't obvious from git history.

## What the fake does

The fake sits between the tester
(a microcontroller that types keys)
and a real computer.
It presents as a USB CDC device to the real computer
(so test results land on disk)
and as a USB host to the tester
(so it receives HID and CDC traffic).
On `#` it turns its on-board LED on;
on backspace it turns it off;
on `|` down it flashes blue.
The tester's brightness sensor sees the LED edge and times it.

The fake's behavior is intentionally low-fidelity:
a configurable processing delay plus a fixed refresh cadence,
both compile-time constants.
Its purpose is to exercise the brightness-sensing circuit
and confirm end-to-end latency numbers, not to be a
realistic computer.

## Hardware shape

-   Pimoroni Tiny 2350 to start.
    Alternatives in `docs/microcontroller_board_options.md`.
-   Native USB → CDC device (and flashing).
-   PIO USB on `GPIO6` (D-) and `GPIO7` (D+) → USB host
    for HID and CDC from the tester.
-   On-board RGB LED on pins 18/19/20, active-low.

The native-as-device, PIO-as-host arrangement was driven by
flashing ergonomics.
The reverse arrangement is preserved in
`docs/using_native_for_host.md` in case it has to come back.

## How to work in this directory

-   `README.md` is the canonical spec.
    Update it when scope changes.
-   `dev_log/` uses `YYYY-MM-DD-slug.md`.
    Capture the reasoning behind decisions and pivots,
    not the diffs—git already has those.
    A purely cosmetic pass doesn't need its own log entry.
-   Open questions live in `docs/issues.md`.
-   Build and flash workflow on a Linux host is in
    `docs/build_in_terminal.md`. The PlatformIO sidebar in the
    devcontainer doesn't see this project (workspace root is the
    multi-project repo, not a project), so drive `pio` from the
    terminal and flash from the host via BOOTSEL.

Before suggesting docs edits, read `README.md`, `DEV_PHASES.md`,
`docs/architecture.md`, and the latest `dev_log/` entry.
The repo-wide prose conventions
(Vale, semantic line breaks, sentence-case headings,
em dashes without spaces, four-space list indents, contractions)
are in `/workspace/.claude/CLAUDE.md`.
