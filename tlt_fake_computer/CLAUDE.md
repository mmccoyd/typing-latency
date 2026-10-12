# Fake computer—agent notes

A small RP2350 firmware that simulates a computer and display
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

-   Raspberry Pi Pico 2 with headers or Pico 2 W with headers,
    both RP2350 boards; the build is in `docs/03_build/building.md`.
    The firmware moved here from the Pimoroni Tiny 2040 on 2026-10-05,
    so a page that still says RP2040, GP7, or Cortex-M0+ predates the move.
    Alternatives in `dev_docs/microcontroller_board_options.md`.
-   Board's native USB connector is USB host.
-   Off-board 3 or 5 mm LED on pin GP15.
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
then `docs/10_internals/rust_pwm_plan.md` and
`docs/13_development/dev_phases.md`.

The repo-wide prose conventions
(Vale, semantic line breaks, sentence-case headings,
em dashes sparingly, four-space list indents, contractions)
are in `.claude/CLAUDE.md` at the repo root.

## Rust

How Rust is written here is in `RUST.md` beside this file:
the conventions for what a lint can't see,
and the Embassy source to read before proposing a structure.
Read it in full before writing, reviewing, or proposing any Rust
in this directory, and again after a context compaction.
The lints in `Cargo.toml` and `clippy.toml` are the floor;
left to defaults, generated Rust comes out as C with Rust syntax,
and `RUST.md` is the correction.

Before presenting Rust, run these,
since the edit hook runs only `rustfmt` on the one file,
the `rustdoc` lints run only under `cargo doc`,
and an `expect` under `cfg_attr(not(debug_assertions), …)` can only
warn in a release build:

```bash
cargo fmt --all --check
cargo clippy --workspace
cargo clippy --workspace --release
cargo test-host
cargo clippy-host
cargo doc --workspace --no-deps --document-private-items
```

A plain `cargo test` fails: the default target is the board.

## Interaction

A list of file locations, such as review findings, may be asked for
as a Neovim quickfix file as well, for walking with `:cfile`.

-   Write it untracked in this directory, named `<topic>_fixes.qf`,
    with paths relative to here.
-   One item per line, `path:line:col: message`, with the line
    numbers taken from the files as they are now, since they're often
    being edited in parallel.
-   Keep the order of the chat list, and start each message with the
    chat item's tag, such as `S3`, so the two can be read together.
-   On "recheck," regrep and rewrite the file to only what's still
    open, and empty it when nothing is.
