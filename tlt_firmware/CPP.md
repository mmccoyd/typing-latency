# C++ conventions for the firmware

How C++ is written here, for the things a formatter or lint can't see.
The floor is clang-format, cpplint, and the compiler warnings.
The Rust port of this firmware is planned,
so where C++ and Rust share an idea, the rule here matches
`tlt_fake_computer/RUST.md`, and a rule's Rust counterpart is named
where it has one.

The code follows these rules, so a break is a defect, not a backlog.

-   In code you're changing, fix it.
    If the fix isn't part of your change, it's its own commit.
-   In code you're not changing, report it and leave it.
-   A new rule lands with the sweep that makes the code follow it,
    or names what it leaves unswept.

## The floor

-   C++23, matching what `pico-core` builds with.
    A feature newer than C++17 comes in deliberately, one at a time,
    and is listed here when adopted:

    -   `std::expected`
    -   defaulted comparisons through `operator<=>`
    -   `std::span` for a pointer and count
    -   designated initializers
    -   a range algorithm called on a container, as
        `std::ranges::transform`
    -   `std::in_range` for a compile-time check ahead of a narrowing
        cast, in a `static_assert` or a `consteval` function
    -   `constinit` on a variable with static storage
    -   `using enum` inside a `switch` body
    -   a `requires` clause on a member of a class template,
        in place of `std::enable_if`
    -   `std::string_view`'s constructor from a range, for a view of
        a whole `std::array<char, N>` that holds text alone,
        `std::string_view(summary.hist)`.
        A buffer filled part way passes its end or length instead.

    Kept out for code size or weight: `std::format` and `std::print`,
    range views and their pipelines, coroutines, and modules.
-   `clang-format` with `BasedOnStyle: Google`, 80 columns.
    It's the authority on layout, so don't hand-format against it.
-   `cpplint` with the filters in `CPPLINT.cfg`.
-   `clang-tidy` with the checks in `.clang-tidy`,
    each one there for a rule in this file.
-   `-Wall` everywhere, and `-Wconversion` on this project's own libs
    through each `library.json`.
    `system_includes.py` marks foreign headers as system so they stay
    quiet.
-   A `NOLINT` names its category.

## Names

-   Names follow the Google C++ style: `PascalCase` for types and
    functions, `snake_case` for variables and files, a trailing `_` on
    data members, and `kPascalCase` for constants and enumerators.
    The port renames functions and constants to Rust's casing
    mechanically, so don't bend a C++ name toward it.
-   A name says what the thing is or the job it does:
    `FrameIndexer`, not `Chain`.
-   A value with a unit names it: `time_us`, `SpanMs`, `CrossUs()`.
    In a comment the unit is `μs`, not `us`.
-   An accessor that only returns a member is named like a variable,
    usually the member without its `_`, and with no `Get`:
    `latencies()`, `value()`.
    A mutator that only stores one is `set_` and that name:
    `set_start()`.
    It's the Google form for an accessor and the name Rust gives one.
    `Latencies()` would collide with the member's type.
    A function that works for its answer keeps a verb that says what
    the work is.
-   Everything is in `namespace typing_latency_tester`,
    except the sketch, `src/main.cpp`:
    Arduino declares `setup` and `loop` at global scope,
    and the sketch's own state goes in an anonymous namespace.

## Types

-   Put the domain in types.
    `RawBright` and `CleanedBright` are different brightness units,
    and a bare `int32_t` is neither.
-   A point in time and a span between two are different types:
    `Microseconds` and `Milliseconds` are 64-bit clock readings,
    `SpanUs` and `SpanMs` are 32-bit distances the code bounds,
    and `OffsetUs` is a signed distance from a reference.
    `SpanOf` is the one place an offset becomes a span.
    Rust's `Instant` and `Duration` draw the same line.
-   A type earns its place by carrying an invariant or information,
    not by matching a noun in the docs.
-   A type that another class's signature, a test, or the wire names
    lives at namespace scope, in the header of the class it belongs
    to, as `GoalFail` sits above `Baseline`.
    Nest a type only when nothing outside the class names it,
    as `Sampler::ABSampler`.
-   A choice is an `enum class` with an explicit underlying type,
    `enum class ReadsError : uint8_t`.
    There are no plain `enum`s.
-   A constant is `constexpr`, and one derived from others is computed
    from them, as `kBGoalHoldSubSamples` is from `kBGoalHold`.
    A compile-time check on constants is a `static_assert` beside them.
-   A `static_assert` states its condition directly,
    `static_assert(std::in_range<uint16_t>(0x0fff * kSubSampleScale))`.
    A member or constant isn't created only to feed one:
    its name reads as something the code uses.
    A name that two asserts share, or that names a term of a sum,
    stays.
    A check on what a member can hold sits beside that member.
-   An alias is `using`, not `typedef`.
-   A single-argument constructor is `explicit`.
-   A struct literal names its fields when the struct has two or more,
    `FitLine{.slope = slope, .intercept = intercept}`.
    Two fields of one type swap in a positional literal
    without a compile error.
    Rust's struct literals name every field.
    The tests are exempt, through `test/.clang-tidy`:
    their script rows and brightness points read as tables of values,
    and naming each field would bury them.

## Functions and flow

-   No exceptions.
-   A function with no value to give, where that's a normal answer,
    returns `std::optional<T>`, as `BGoal()` does when the baseline
    ranges leave no gap to place a goal in.
    That's Rust's `Option`.
-   A function that can fail returns `std::expected<T, E>`,
    Rust's `Result`.
    `E` is an `enum class` naming the ways to fail, as `ReadsError`,
    or a named empty struct where there's one way, as `Lapped`.
    `E` is never `bool`: it has no name, and one of its two values
    means nothing.
-   A plain `bool` return is for a question, `IsAllowed()`.
    It doesn't report whether the call worked.
-   A function returns its value.
    It doesn't take a pointer to fill and return a `bool`.
-   A function whose return is the point of the call is
    `[[nodiscard]]`, as Rust's `#[must_use]`.
-   A function or constructor defined in a header is `constexpr` when
    its body can run at compile time, as `MinMax::Contains` and the
    `Sample` accessors are.
    A `static_assert` or a `constinit` initializer can then call it,
    as Rust's `const fn`.
    A body isn't moved into a header for it.
    One that calls a library function that isn't `constexpr` on every
    compiler stays unmarked, as `abs(RawBright)` does over `std::abs`.
    An accessor of a class whose constructor is in a `.cpp` stays
    unmarked too, as no object of it exists at compile time:
    `RefreshModel`, and `Sampler`, which holds one.
    An override of a `virtual` in `pal/` isn't marked,
    as the seam's own declaration isn't.
-   Conversions are `static_cast`, never a C-style cast.
    `-Wconversion` flags the implicit ones.
-   A parameter that a function ignores keeps its name in a comment,
    `void Color(uint32_t /*color*/) {}`,
    so the signature still says what the caller passes.
    Rust writes it `_color`.
    A local whose value is dropped is assigned to `std::ignore`.
    Neither is a `(void)` cast.
-   A loop over a container is a range-`for`.
    An index loop is for where the body uses the index.
-   A `switch` on an `enum class` lists every enumerator and has no
    `default`, so `-Wswitch` names the `switch` a new enumerator
    missed, as Rust's `match` does.
    A `using enum` as the first line of the `switch` body lets the
    `case` labels drop the type, as `WireName` does.
    That's its only place: everywhere else an enumerator keeps its
    type's name.
-   An enumerator printed as a number is a `static_cast` to the type
    the call takes, not `std::to_underlying`.
    The `uint8_t` it returns is ambiguous among the `TltPrint::print`
    overloads on the device, and compiles on native.
-   `virtual` is for the platform seam in `pal/`, `Board` and
    `TltPrint`, where the device and the native tests each supply
    theirs.
    Nothing else uses inheritance; in the port each seam is a trait.
-   A macro is for what only the preprocessor can do:
    an include guard, board selection such as `HAVE_NEOPIXEL`,
    a library's configuration switch,
    or a name that Arduino code expects, such as `DEC` and `HEX`.
    A value is `constexpr`.

## Memory and shared data

-   No heap allocation in the sampling path:
    no `new`, `delete`, or `malloc`.
    A buffer is a `std::array` plus a count.
-   A variable shared with an interrupt handler is `volatile`
    and 32 bits or smaller.
    It has one writer, named in a comment on its declaration,
    or every write to it is a plain store, as a flag set in the
    handler and cleared in the main loop.
    Its increment is written out, `laps = laps + 1`,
    since `++` on a `volatile` is deprecated.
    It isn't `std::atomic`: on the RP2040 an atomic `++` calls a
    routine in flash, which a handler kept in RAM must not wait on.
    In the port each one is an atomic.
-   A variable at file scope, and a `static` local, is `constinit`:
    the build sets its first value, so it's ready before any code runs
    and doesn't depend on the order files initialize in.
    A class of this project gets a `constexpr` constructor for it,
    and a `std::array` an empty `{}`, which clang needs.
    The exception is an object of a library class with no such
    constructor, as `usb_hid` and the `Bounce2` buttons.
-   A null pointer is `nullptr`.
-   File-local functions and state go in an anonymous namespace,
    not behind `static`.

## Files and libraries

-   Logic with no hardware in it goes in `tlt_common`,
    where the native tests reach it.
    Board-specific code stays in `tlt_device`.
-   Test parameters live in `tlt_common/src/config.h`,
    and pin assignments in `tlt_device/src/board/pins.h`.
-   A header or `.cpp` file opens with a one-line `//` description,
    an empty `//`, the SPDX pair, then any longer `//` block.
    In a header, the include guard follows.
    A `.cpp` file may skip the description and open with the pair.
    The description ends with a period,
    as the `//!` line it becomes in the port does.
    The SPDX pair stays within the first 10 lines,
    which is as far as cpplint's `legal/copyright` reads.
-   The include guard is the full path in capitals,
    `TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_CROSSING_TRACKER_H_`.
-   Includes are grouped, a blank line between: in a `.cpp` its own
    header first, then the standard library,
    then this project's headers in quotes.
    A project include is relative to its library's `src/`,
    `"sample/crossing_tracker.h"`.
    An include that an `#if` selects sits where the condition needs it,
    as `rgb_led.cpp` includes `board/pins.h` ahead of the `HAVE_NEOPIXEL`
    test it defines.
-   A file includes the header of each name it uses.
    It doesn't rely on another header to bring one in:
    a file that names both `Key` and `KeySeq` includes `pattern/key.h`
    and `pattern/key_seq.h`, though the second includes the first.
    The include list then says what the file depends on.
    The exception is a `.cpp` file and its own header:
    it need not repeat an include that its header already has.
    The `pattern/` headers and their users follow this;
    the rest of the tree isn't swept for it.
-   `using namespace` doesn't appear.
-   A header and its `.cpp` named together, in a comment or a doc,
    are `sampler.{h,cpp}`: the shell's brace form, header first.

## Doc comments

A `///` doc comment goes on a declaration: a class, struct, enum,
enumerator, function, method, member, alias, or constant.
It opens with a one-line summary.
Follow it with an empty `///` line, then the details.

```cpp
/// Moves the refresh start by a signed amount of microseconds.
///
/// The start is a phase on the lattice, so a move of less than a frame
/// either way re-anchors the lattice. Rounded to a whole microsecond.
void AdjustStart(impl::MicrosecondsF delta);
```

-   The summary must fit on one line within the comment width.
    If it doesn't fit, shorten it and move the rest into the details.
    Don't wrap it onto a second line.
    `rustdoc`'s indexes show the summary alone, so the port needs it
    to stand by itself.
-   The summary is a sentence that opens with a third-person verb,
    "Adds", "Returns", "Fits", and ends with a period,
    as `rustdoc` summaries do.
    A type's or a value's summary is a noun phrase, also with a period.
-   A test's summary opens with `Test:`,
    then states the claim the test checks as a sentence:
    `/// Test: The wait counts subsamples, not ms.`
    It's one line and ends with a period, as any summary.
-   A doc comment that's only the summary has no empty `///` line
    after it.
-   The doc comment is on the declaration in the header and says what
    a caller needs.
    The definition in the `.cpp` doesn't repeat it.
-   A name from the code is in backticks: `` `kBGoalHoldSubSamples` ``.
-   A stateful helper that the caller's loop drives opens by naming
    that role, "Iterator body, called once per detection, that …",
    before the mechanism.
-   Doc comments are `///` lines.
    `/** */` blocks don't appear.

## Other comments

-   The top-of-file comment is plain `//`, for the reader opening the
    file.
    State that the file's functions share is described there,
    each item named by its class or what it is,
    since a header's reader can't see the variable.
    A fact about one function goes on that function.
-   Inside a body, a short `//` comment sits above each meaningful
    block and says why the block exists or what it accomplishes.
-   A comment describes the code as it is.
    Words such as "now", "still", and "used to" narrate a change,
    and that belongs in the commit message.
-   One owner states a mechanism: the class comment and the method
    that does it.
    A caller's comment names the call and, at most, points at the
    owner.
-   Comments use semantic line breaks,
    and a comma where an aside would take a dash.
-   Use the specific verb.
    "The `end` report sends the fit", not "the report carries the fit".
