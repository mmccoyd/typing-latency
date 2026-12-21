# Patterns

Patterns define what's typed to test the latency:
the keys that go from `A` to `B` and back.
They're defined here, in `src/pattern/`,
and the **Pattern** button cycles through
the patterns listed for it in `src/config.h`.

An example is the `kHash1` Pattern
that adds the hash character `#`, a sequence of one key,
and later deletes it, a sequence of one key (backspace).

## Structure of the code

A `Pattern` structure is built from a few parts:

-   `Key` (`key.{h,cpp}`): a HID key with modifiers
-   `KeySeq` (`key_seq.{h,cpp}`): a sequence of Keys typed in one
    phase of the pattern.
    Each is limited to 16 Keys, `KeySeq::kCapacity`.
    A longer sequence fails the build.
-   `Pattern` (`pattern.h`): a `KeySeq` for each phase of using a pattern,
    such as for setup, `A` → `B`, `B` → `A`, and cleanup.

The patterns themselves are in `patterns_defined.{h,cpp}`:

-   The patterns, `patterns::kHash1`, …:

    -   Declared `extern const Pattern kHash1` in `.h`.
        Each describes its name, typical use,
        what it assumes in the window,
        and a line by line sketch of what it does.
    -   Defined `constexpr Pattern kHash1` in `.cpp`.

-   The list of all of them `patterns::kDefined` in `.h`:
    `inline constexpr std::array kDefined{&kHash1, ...}`

The **Pattern** button cycles through the list in:

-   `kPatternsActive` (`src/config.h`):
    `constexpr std::array kPatternsActive{&patterns::kHash1, ...}`

Advancing through that list is managed by:

-   `PatternsActive` (`patterns_active.{h,cpp}`)

## Sequence length

Longer sequences are mostly useful for preparing the typing area
ahead of time, including putting a prefix of a word before typing
the final character,
such as `keywor` before typing `d`.
The timed part, `A` → `B`, should stay short, or the results won't be
very meaningful.

## Immutable

The patterns and lists are deliberately immutable at runtime
to simplify reasoning about the code.
Only the selection of the current pattern
changes while the tester is running.

## Adding patterns

-   New patterns need to be

    -   Declared in `patterns_defined.h`
    -   Defined in `patterns_defined.cpp`
    -   Added to `patterns::kDefined` in `patterns_defined.h`
        (or it will miss being tested)
    -   Optionally listed in `config.h`'s `kPatternsActive`.

-   A sequence longer than 16 keys needs increasing `KeySeq::kCapacity`.
