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

## Rust conventions

How Rust is written here, for the things a lint can't see.
The lints in `Cargo.toml` and `clippy.toml` are the floor.
Left to defaults, generated Rust comes out as C with Rust syntax:
free functions over global registers, public raw atomics,
a `bool` beside a value.
These rules are the correction.

Before proposing a structure, read the driver's source at the pinned
Embassy commit, under `$CARGO_HOME/git/checkouts/embassy-*/`.
It's the reference for what's public and for the shape a driver takes.

Types:

-   Put the domain in types whose methods are the only allowed behavior.
    `Micros32` compares only by distance; `HeldWord` only stores,
    and stores a `Key`.
-   A precondition goes in the argument's type before it goes in a doc
    comment: `NonZeroU16` for a counter that's past 0, an enum for a
    choice, a bounded newtype for a range.
    "Assumes" in a doc comment marks a type that's missing.
-   A type earns its place by carrying an invariant or information,
    not by matching a noun in the docs.
    A point in time and a span between two are different types, as
    `Instant` and `Duration` are, so a span can't be added to a span
    or passed where a point goes.
    A bare integer with a `_us` suffix is for a value leaving the
    program, as a log field.
-   A name says what the thing is: `Keypress`, not `Record`.
-   Don't use a fieldless struct of associated items as a namespace.
-   If an enum already says it, carry the enum.
    Don't flatten it to a value plus a `bool`.
-   Configuration that's fixed goes in a struct built once,
    and its method takes only what varies per call.

Functions and flow:

-   A check and the read it guards are one function returning `Option`.
-   Early returns use `let … else`, so the path reads straight down.
    In a function that itself returns `Option` or `Result`, the early
    return is `?`.
-   Chain `Option` and iterator methods when one value is being
    transformed.
    Use plain statements when a function collects several values
    or its steps are side effects.
-   A function returning more than two things returns a named struct,
    so the call site names what it takes.
-   `#[inline(always)]` is for what runs from RAM: the press path's
    helpers and the core functions they call, and the system check's
    spins. Nothing else carries it.

Hardware and shared data:

-   Logic with no hardware in it goes in core, where it's host-tested.
    The binary holds what touches a register, a peripheral, or the
    executor, and nothing more.
-   One owning struct per peripheral.
    Thread-mode code reaches the hardware through its `&self` methods.
-   A `&self` or `&Type` taken only as proof that the hardware runs is
    the pattern, where the driver gives no path to the register.
    Its `#[expect(clippy::unused_self)]` reason says "proof the slices
    run" and no more; the argument lives here.
-   A handler has no `self`, as in Embassy's own drivers.
    The functions it calls are `pub(super)` associated functions
    of the owning struct, in their own `impl` block documented as the
    handler side, as Embassy's handlers reach theirs through a type.
    Embassy's usual approach, state behind a critical-section mutex,
    would put a lock on the press path, which the latency budget
    doesn't allow; atomics and the type's own methods stand in.
-   A handler that owns no peripheral keeps its steps as associated
    functions of its handler type. State it keeps between calls is a
    static local to the one function that uses it.
-   Prefer the driver's API to the PAC where it has one.
-   Raw register words stay in the module that owns the register.
    Its API speaks in domain types.
-   A hardware number is written once,
    or asserted against the peripheral token it names.
-   A shared static gets a type exposing only the access its row in
    `docs/10_internals/rust_shared_data.md` allows.
-   A constructor takes what it depends on as an argument,
    so the compiler checks the init order.
    A bundle of peripherals gets one consuming method that starts
    them in order.

Stubs and phasing:

-   A stub is `todo!("what, which phase")`.
-   Code that reaches a `todo!()` isn't called from a live entry point:
    `main`, a spawned task, or a bound handler.
    Write the path as its own function and wire it in when its steps
    have bodies.
-   An item waiting for its caller carries `#[expect(dead_code)]`
    with a reason naming what will use it, so it warns once it's used.

In a `const fn`, reach for what `core` already does in const before
writing a walker: `from_str_radix`, a `match` on byte-string literals,
`NonZero::new`.
Where a walk is needed, use slice patterns, not an index.
A widening `as` is what the language allows there, since `From` isn't
const, so don't contort one for a lint.

Doc comments are concise.
Every item has one, private fields included.

Before presenting Rust, run these,
since the edit hook runs only `rustfmt` on the one file
and the rustdoc lints run only under `cargo doc`:

```bash
cargo fmt --all --check
cargo clippy --workspace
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
