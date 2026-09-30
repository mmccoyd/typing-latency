# Fake computer—agent notes

A small RP2040 firmware that simulates a computer and display
so the Typing Latency Tester has something to test against.

-   `docs/01_overview/` and `docs/09_reference/` are the spec
-   `docs/03_build/` is how the breadboard and firmware are built
-   `docs/05_use/` is watching the logs while testing
-   `docs/10_internals/` is the design
-   `docs/13_development/` is the phasing plan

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
On `#` it turns an external LED on;
on backspace it turns it off.
The tester's brightness sensor sees the LED edge and times it.

The fake's behavior is intentionally low-fidelity:
a configurable processing delay plus a fixed refresh cadence,
both build-time constants.
Its purpose is to exercise the brightness-sensing circuit
and provide data to confirm end-to-end latency numbers,
not to be a realistic computer.

## Hardware shape

-   Pimoroni Tiny 2040.
    Alternatives in `dev_docs/microcontroller_board_options.md`.
-   Board's native USB connector is USB host.
-   Off-board 3 or 5 mm LED on pin GP7.
-   Flashing is via SWD and a Pi Debug Probe.

## How to work in this directory

-   The spec, overview plus reference, is canonical.
    Update it when scope changes.
-   `docs/` is a local Sphinx doc build tree built with
    doc build commands in the `tlt_fake_computer/docs/README_DOCS.md`.
-   Open questions live in `dev_docs/issues.md` when present.
-   Build and flash workflow on a Linux host is in
    `docs/03_build/flashing_firmware.md`.
    The user will flash from the host via SWD.

Before suggesting docs edits, read the spec folders at the top,
then `docs/10_internals/architecture_rust.md` and
`docs/13_development/dev_phases_rust.md`.

The repo-wide prose conventions
(Vale, semantic line breaks, sentence-case headings,
em dashes sparingly, four-space list indents, contractions)
are in `.claude/CLAUDE.md` at the repo root.
