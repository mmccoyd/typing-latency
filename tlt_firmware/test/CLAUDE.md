# Test directory conventions

Native (host) GoogleTest suite.
Device builds skip these via `test_ignore = *` in `platformio.ini`.

## Run

```bash
pio test -e native_test                       # full suite
pio test -e native_test -f refresh/test_delay    # one group
```

`main_test.cpp` must `return RUN_ALL_TESTS();`—discarding
the return makes `pio test` report success on test failure.

## Layout

```
test/
  <group>/<test_dir>/<topic>_test.cpp   one TEST per concern
  _shared/<helper>.h                    helpers that suites share
  native_build_smoke/main.cpp           fake-main smoke build
  main_test.cpp                         gtest entry
  .clang-tidy                           the firmware's checks, less one
```

`<group>` is loosely the area under test, for example `board/` or `sample/`.
Test file names end in `_test.cpp`—a project rule, not a pio rule.

`test/native_build_smoke/` isn't a test suite. It's the source for the
`native_main` env, which links host code under a fake `main()` so you can
catch missing symbols and link errors without running the full GoogleTest
suite.

## Auto-discovery

PlatformIO walks `test/` and treats any directory whose name starts with
`test_` as a discoverable suite. Parent directories like `sample/` are
namespacing—they don't need the `test_` prefix and aren't suites
themselves. Adding a new suite needs no `platformio.ini` change.

`pio test --list-tests -e native_test` prints what was found.

## Test layout

-   Tests have a one line `/// Test:` comment summarizing what they do.
-   Use `TEST` by default. Reach for `TEST_F` only when:
    1.  two or more tests in the same file share setup, or
    2.  inlining the setup would make the test body harder to skim
        than the fixture would (rough threshold: ~10+ lines of setup).

    A single test with three lines of setup belongs inline. A single
    test with a 20-line scripted-board build-up earns a fixture for
    readability alone.

## Stubbing the board

Use `BoardFake` from `tlt_native`—the clock starts at 0 and advances
only on `delay*()` calls, or `AdvanceClock()` for a 64-bit jump, and its
sensor stream is a function of time,
flat at 40 of 4,095 until `set_read_source` replaces it.
For tests that need scripted brightness, give it a `ReadSource` rather
than mocking `Board` directly. The canonical example is
`BoardFakeScripted` in `test/_shared/board_fake_scripted.h`,
which feeds a piecewise-constant brightness time line.


## Shared helpers

When a helper (a fixture base, a custom fake, a builder function) ends
up needed by more than one place, promote in stages:

1.  **Local first.** Keep the helper in the suite that introduced it
    until a second consumer actually appears. The cost is one
    duplicated copy if a second consumer ever shows up; the benefit
    is no premature abstraction and no cross-suite coupling.
2.  **Promote to a `_shared/` directory** within the smallest parent
    that contains every consumer (for example, `test/sample/_shared/`
    if two `sample/test_*` suites need it).
    PlatformIO puts `test/` on the include path, so a suite includes
    one by its path from there, such as `"_shared/print_text.h"`.
3.  **Promote to `tlt_native`** (or another production lib) if the
    helper is a fake of a production interface. `BoardFake` itself
    took this path—a fake of `Board` belongs alongside `Board`.

The trade-off at step 1 is discoverability: a helper buried in one
suite is invisible to the rest. That's fine—the second consumer
discovers it the moment they need it.
