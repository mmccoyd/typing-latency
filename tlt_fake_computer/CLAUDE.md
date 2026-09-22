# Fake computer—agent notes

A small RP2040 firmware that simulates a computer and display
so the Typing Latency Tester has something to test against.

-   `docs/` has the documentation
-   `docs/01_overview/` is the spec
-   `docs/05_internals/` is the design
-   `docs/07_development/` is the phasing plan

## What the fake does

The fake sits between the tester
(a microcontroller that types keys)
and a real computer.
It presents as
a USB host to the tester
(so it receives HID and CDC traffic)
and forwards CDC traffic via UART
and a Pi Debug Probe to the real computer
(so test results land on disk).
On `#` it turns its on-board LED on;
on backspace it turns it off.
The tester's brightness sensor sees the LED edge and times it.

The fake's behavior is intentionally low-fidelity:
a configurable processing delay plus a fixed refresh cadence,
both compile-time constants.
Its purpose is to exercise the brightness-sensing circuit
and confirm end-to-end latency numbers, not to be a
realistic computer.

## Hardware shape

-   Pimoroni Tiny 2040 to start.
    Alternatives in `dev_docs/microcontroller_board_options.md`.
-   Board's native USB connector is USB host.
-   On-board RGB LED on pins 18/19/20, active-low.
-   Flashing is via SWD and a Pi Debug Probe.

## How to work in this directory

-   `docs/index.md` and `docs/01_overview/` are the canonical spec.
    Update them when scope changes.
-   `docs/` is a local Sphinx doc build tree built with
    doc build commands in the `tlt_fake_computer/docs/README_DOCS.md`.
-   Open questions live in `dev_docs/issues.md` when present.
-   Build and flash workflow on a Linux host is in
    `docs/03_build/how_to_build_in_terminal.md`.
    The user will flash from the host via SWD.

Before suggesting docs edits, read `docs/01_overview/`,
`docs/07_development/dev_phases_rust.md`,
`docs/05_internals/architecture_rust.md`,
and `docs/01_overview/keypress_operation.md`.
The repo-wide prose conventions
(Vale, semantic line breaks, sentence-case headings,
em dashes sparingly, four-space list indents, contractions)
are in `.claude/CLAUDE.md` at the repo root.
