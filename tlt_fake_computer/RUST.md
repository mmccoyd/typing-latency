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
