# Rust conventions for the fake computer

How Rust is written here, for the things a lint can't see.
The lints in `Cargo.toml` and `clippy.toml` are the floor.
Left to defaults, generated Rust comes out as C with Rust syntax:
free functions over global registers, public raw atomics,
a `bool` beside a value.
These rules are the correction.
The checks to run before presenting Rust are in `CLAUDE.md` beside
this file.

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
-   A zero-size token, or a reference taken only as proof, says a
    precondition was met: `LedRest` that the slices run,
    `NonZeroU16` from `settled_counter` that the read is settled.
    Only the function that establishes the fact constructs one,
    so holding one is the check.
-   A type earns its place by carrying an invariant or information,
    not by matching a noun in the docs.
    A point in time and a span between two are different types, as
    `Instant` and `Duration` are, so a span can't be added to a span
    or passed where a point goes.
    A bare integer with a `_us` suffix is for a value leaving the
    program, as a log field.
-   A core type derives `Debug`, and `Clone, Copy, PartialEq, Eq` in
    that order where its values compare.
    `PartialOrd, Ord` only where magnitude is the comparison:
    `Span32` has it, `Micros32` must not.
    A `const fn new()` with no arguments gets `impl Default` beside
    it, since `Default` can't be const.
-   A name says what the thing is: `Keypress`, not `Record`.
-   A cheap view is named by what it yields, `us()`, `raw()`,
    `color()`, with no `get_`, `as_`, or `to_` prefix.
    `new` is the one constructor that takes the type's fields;
    a constructor from something else is named by what it reads from,
    `from_us`, `pressing(key)`, `low_word(time_us)`.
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
-   A method that changes state and returns the one thing the call was
    for carries `#[must_use = "…"]` naming what a dropped return loses:
    a `Line` from `Scribe`, a `Found` from `Scanner`, a press from
    `PriorKey::new_press`.
    `must_use_candidate` is off, so this is by hand.
-   A function that never returns is `-> !`.
    Where the type goes inside a generic, as `select`'s `Either` needs,
    it's `Infallible`, the stable spelling, and the caller's
    `match never {}` closes the arm.
-   `#[inline(always)]` is for what runs from RAM: the press path's
    helpers and the core functions they call, and the system check's
    spins. Nothing else carries it.
    The check is the ELF: a `__Thumbv7ABSLongThunk__` symbol at a RAM
    address, `0x2000…` on the RP2350 as `memory.x` lays it out, names
    a flash function called from RAM.
    `llvm-nm` from the toolchain's `llvm-tools` lists them; read the
    debug ELF, since a release build compiles the handler out until
    phase 4.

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
-   An atomic's `Ordering` is `Relaxed` unless the access orders
    another memory access, and then the comment says which.
    A `compiler_fence` says what it keeps on which side.
-   `unsafe` appears where the compiler requires the keyword and
    nowhere else: a trait's `unsafe fn`, `#[unsafe(link_section)]`,
    an `unsafe extern` block.
    Registers go through the PAC's safe API and DMA addresses come
    from `as_ptr`, so there's no `unsafe` block to document; if one
    appears, its `// SAFETY:` names the invariant.
    Core forbids it: `#![forbid(unsafe_code)]`.
-   A constructor takes what it depends on as an argument,
    so the compiler checks the init order.
    A bundle of peripherals gets one consuming method that starts
    them in order.

Modules and imports:

-   A module is `name.rs` beside a `name/` folder, never `mod.rs`;
    `mod_module_files` holds it.
-   A parent re-exports what its siblings need with `pub(crate) use`
    at its top, so a sibling names `led::Arrival`, not the file.
    Core's `lib.rs` re-exports the value types the units pass between
    them.
-   Imports are grouped std, external, then `super` and `crate`, a
    blank line between, one item per line within a path's braces as
    rustfmt leaves them.
    A trait imported only for its methods is `as _`.
-   Comments wrap at 80 by hand; rustfmt doesn't.

Stubs and phasing:

-   A stub is `todo!("what, which phase")`.
-   Code that reaches a `todo!()` isn't called from a live entry point:
    `main`, a spawned task, or a bound handler.
    Write the path as its own function and wire it in when its steps
    have bodies.
-   An item waiting for its caller carries `#[expect(dead_code)]`
    with a reason naming what will use it, so it warns once it's used.
-   An item only a debug build's caller uses carries
    `#[cfg_attr(not(debug_assertions), expect(dead_code, reason = …))]`,
    so debug and release both lint clean; a crate only that caller
    uses gets the same at the crate root, for `unused_crate_dependencies`.
    The release clippy run in the presenting checks is what sees an
    `expect` of this shape go stale.

In a `const fn`, reach for what `core` already does in const before
writing a walker: `from_str_radix`, a `match` on byte-string literals,
`NonZero::new`.
Where a walk is needed, use slice patterns, not an index.
A widening `as` is what the language allows there, since `From` isn't
const, so don't contort one for a lint.
A compile-time check on constants is a `const _: () = assert!(…)`
beside them, as `pwm_slices.rs` checks each DREQ against its slice;
inside a function it's an inline `const { assert!(…) }` block.
An associated const's assert runs only when the const is read, so a
check lives in one of those two places or in the constructor, not
there.

A type's log spelling is a `const fn` on it returning `&'static str`:
one fixed name per variant, `hash`, `cdc_refused`, which is all a
`const fn` can give and all the log's vocabulary needs.
Core doesn't depend on `defmt`.
A presentation with values in it, fields and numbers, is
`defmt::Format` in the binary, derived or written with `defmt::write!`,
which formats on the host from the interned string and the raw bytes;
core's names go in as `{}` arguments.

Doc comments are concise.
Every item has one, private fields included.

-   A function that can panic says so under `# Panics`, private or
    not; clippy checks only `pub`, and only the function's own body,
    so the rest is by hand.
    -   Its own `assert!`, `panic!`, `unwrap`, or `expect` always
        counts, and a `debug_assert!` as "In a debug build".
        A check on the hardware or the design counts as much as one
        on an argument: a halt is behavior the log's reader sees.
    -   A panic in something it calls counts when the function's own
        arguments can trigger it, at any depth.
        It's written "As `Micros32::at_or_before`: …", with the
        condition in this function's terms.
    -   Not counted: a callee's panic that no argument reaches,
        one the types or a `const` assert already rule out,
        and a `todo!()` stub, whose body is the statement.
-   A type whose behavior is a sequence, a lifecycle, a planner, gets
    one `# Example` doctest running the sequence, so the doc can't
    drift from the code; `Link`, `Status`, and `Planner` have theirs.

Tests:

-   Tests live in a `#[cfg(test)] mod tests` at the end of the file
    they test, with `use super::*`; `tests_outside_test_module` holds
    it.
-   A test name reads as the rule it checks, `a_held_key_is_one_press`,
    `late_when_the_delay_ends_on_currents_tick`, and checks one rule.
-   A panic that's part of the contract is a
    `#[should_panic(expected = "…")]` naming the fragment of the
    message the contract promises.
-   Fixtures are `const`s where the constructors are const, with a doc
    line each; a helper that builds a case has one too.
-   An `assert!` carries a message where the condition doesn't read as
    the rule.
-   Host tests run with `cargo test-host`; a plain `cargo test` fails,
    since the default target is the board.
