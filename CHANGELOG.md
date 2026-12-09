# Changelog

Notable changes to the Typing Latency Tester project.

## [v0.1.0-alpha.9] — 2026-09-13

Covering: `firmware` 0.1.0-alpha.9, `protocol` 0.1.0a9, `graph` 0.1.0a9

For the safety of the user's computer, the firmware guards against
the `return` or `tab` keys being sent over its HID keyboard connection.
The user's computer would often interpret those as a request
to run a command or to shift the input focus.
The AI container setup was moved to a separate repository,
and the firmware gained its own version number.

### User-visible changes

#### Firmware 0.1.0-alpha.9

-   For the user's computer security, `return` and `tab` were removed
    from the tester's typed strings and guarded against in the USB send path.
-   The initial keypress time is randomized for each run,
    de-syncing it from the host's 1 ms USB polling phase.
-   Three sub intervals are used, not four, so the graph shades are distinct.
-   Has its own version number, which is sent at boot and test start
    and used for the firmware `.uf2` file names on GitHub.
    Decoupling firmware version bumps from other components.
-   `device_message_us` and `hid_press_que_timestamp_us` are
    sent as holding unsigned 64-bit values,
    removing wrap issues.
-   The default Hz list drops `59.95`.

#### Protocol 0.1.0a9 (`tlt-protocol`)

-   Required fields `firmware_version` and `b_goal` added.
-   `device_message_us` and `hid_press_que_timestamp_us` are documented
    as holding unsigned 64-bit values, removing wrap issues.
-   License text added.
-   Version 0.1.0a9 used for the initial release test, not 0.1.0.
    No versions had been released yet,
    so this and the above protocol changes don't bump the protocol version.

#### Graph 0.1.0a9 (`typing-latency`)

-   The tester's brightness goal line is shown, not a re-derived one.
-   More distinct brightness trace colors from firmware's fewer sub intervals.
-   `py.typed` markers added.
-   Package metadata prepared for PyPI.

#### Documentation

-   User documentation
    -   Intro starts with use and graph images, showing the graph utility CLI.
    -   Computer and data safety is updated.
    -   Issues page is a diagnostic troubleshooting guide.
    -   Accuracy is discussed briefly.
    -   Windows serial ports and cursor settings are described.
    -   Verification page covers checking the prebuilt firmware downloads.
    -   Operation diagram is improved and shows above the overview index.
    -   Graph examples show a latency tail separate from a multi-key pattern.
    -   Figures have captions and improved alt text.
    -   Clock drift is explained with the HID `ack` graph.
    -   Demo and example captures redone with new protocol fields and firmware.
    -   Bare data capture with `tio` is described.
-   Issue templates added.
-   Signing key added in `.github/allowed_signers`.
-   README_DEV editing tool tiers are better described; CONTRIBUTING is updated.
-   arch/timing.md describes the three clocks that interact.
-   Serial ports discussion in `tlt_firmware` updated for recent class changes.

### Internal changes

#### Firmware

Changes

-   64-bit times are used, eliminating 71-minute wrap worries.
-   Pattern list API is infallible, allowed by the data's static assert.

Fixes

-   `SampleArray` count is accurate when sampling runs to capacity,
    not over by one.
-   Pattern table init is deferred to first use, not an unspecified ordering.
-   The debug UART's `Clock now, ms` prints at full width, a true
    uptime past 49 days rather than a wrapped one.
-   Overrunning the `DelayUntil` compute budget clamps the extra delay to zero,
    preventing a hang under heavy debug logging.

#### Protocol

-   The capture check path was fixed, and the user documentation examples
    were added to the test.

#### Fake computer

-   Design and notes tidied. Still only a bare skeleton.

#### AI and Docker

-   The AI co-development containment setup was moved
    to the `tl-codev` repository, which will be public shortly.
-   Guidance and commit tooling improved.
-   An AI container privilege escalation route was removed.

### AI use

Work is still AI or human done with human review.
A co-development workflow, not an AI orchestrated agent tree workflow.

## [v0.1.0-alpha.8] — 2026-05-26

The firmware-to-host JSON transport is a formal, versioned protocol.
Users can build firmware from GitHub, and the Python graph utility shows
live measurement feedback and has a more spec-tested core.

### Added

- **JSON protocol** with a published JSON Schema and an importable
  `tlt-protocol` package, so downstream tools consume the stream on a stable
  contract. Adds a `board_boot` message.
- **Users can build firmware from GitHub**: a version tag builds the prebuilt
  boards and stages a draft release; custom `my_*` boards build on every push.
  A fork can download its own firmware without a local toolchain,
  starting from the `my_foo_board` env template.
- **Live status UI** in the host utility during latency measurement.
- Backspace one and three typing patterns, for light to dark AB shift.

### Changed

- **Protocol messages reshaped**: a shared envelope (`data_format_version`,
  `device_message_us`) now wraps every message, and `ab` adopts a less confusing
  naming schema.
- **Stream validation**: the host checks each message against the schema, from a
  version-mismatch warning up to stopping the run.
- User documentation improvements.
- Default board is now the Pimoroni Tiny 2350.
- The AI development environment moves to a bare rootful Docker container
  instead of a host VSCode connected dev container to tighten security.
- Library dependencies bumped to more recent versions.

### Fixed

- Duplicate graph output files are no longer overwritten.
- `rolling_mean` corrected for the two-element case.
- The firmware's typed median now matches the host's `np.median`.

### AI use

Built with the container's AI-assisted workflow,
with pinned dependencies and bounded network egress for more confidence that
the release was committed and built as intended.
Now with a `/verify` test validation step gating commits before they're drafted.
The AI environment was hardened further,
including by disconnecting it from VSCode IPC.
The protocol, host, and CI work were AI-drafted and human-reviewed.
This release broadens the AI-use disclosure.


## [v0.1.0-alpha.7] — 2026-05-11

Development moves to AI-assisted in a VSCode dev container.
Some measurement math is fixed and user documentation improved.

### Added

- **Documentation site** in Sphinx (Read the Docs) with a system
  operation overview diagram, board-neutral firmware and other-board
  wiring guidance, and data-safety guidance up front.
- Code and prose checkers: Pylance, ty, MyPy, gitlint, shellcheck, shfmt,
  hadolint, Typos, Harper, CSpell, Vale, and LTeX.
- Test: C++ test cases for sampling code.
- Test: Initial fake-computer to check latency measurements on.
- Move to **AI-assisted** VSCode dev container and tighten its security
  and code setup.

### Fixed

- Timing is stored in microseconds rather than milliseconds.
- `SampleArray` aligns on elapsed time, with an off-by-one corrected.
- HID timestamps initialize to zero.
- Python host-utility quality pass corrected bugs, graph-module imports,
  and type errors.
- User documentation grammar and spelling fixes.

### AI use

The first release built with substantial AI assistance.
Alpha.6 was the last light-assist version.
Much of the work in this phase was groundwork to do AI-assisted development
safely: a pinned container with some network egress controls, commit-message
gates, agent guidance and permission limits, and a review workflow.
More of the changes and commits are AI-drafted with human-review.


## [v0.1.0-alpha.6] — 2026-03-18

The first version that's fairly polished for the user.
Adds the Python graphing utility and Sphinx documentation.
Multi-pass sampling, C++17 modernization, and strong types.
The last version created with more limited AI assist.

### Added

- **User documentation** in Sphinx (MyST, PyData theme) for future ReadTheDocs
- **Graphing utility** for host shows latency histogram and brightness vs time.
  Based on JSON from microcontroller. Installable as a Python package.
- **Board support**: Adafruit QT Py RP2040; Raspberry Pi Pico 2, not Pico 2W
- **Multi-pass sampling** with sub-intervals for reduced noise
- **Button selectable monitor Hz** for assumed refresh rate
- **Host load reporting** of load prior and CPU during
- **Strong types**: `Brightness`, `Pin`, chrono duration aliases with
  `_ms`/`_us` suffixes
- **Data transport as JSON** `post_end` message for host-side reporting
- **Data transport as JSON** version field; sub-interval and pass IDs in reports
- **Error handling**: adopted `tl::expected` instead of our hand rolled version
- **Platform abstraction**: `TltPrint` replaces direct `Serial.print`
- README, CONTRIBUTING, and issue templates
- AI use disclosure

### Changed

- **C++17 Modernization** : `constexpr`, `[[nodiscard]]`, nested namespaces,
  digit separators, type templates
- **Refresh delay** avoids drift within the interval
- JSON field names clarified
- Clearer class names: `KeySeq` not `Keys`, `RefreshDelay` not `DelayUntil`
- Outer library renamed `tlt_micro/` → `tlt_device/`
- Report code moved into `report/` subdirectory
- Board types `Key` sequences directly, not `Pattern`, reducing linkage
- `Pattern` simplified to struct; `PatternList` uses vector construction
- HID ack timestamp recorded sooner, within the callback

### Fixed

- CDC flush before next typing cycle

### AI use

Last no or light AI assistance version.
Everything through this tag was written
manually or with light GPT-5 mini in IDE support with GitHub Copilot
and web search via Gemini 3.
With the exception of this ChangeLog summary,
which Opus generated the details of.


## [v0.1.0-alpha.5] — 2026-02-22

Shifted to PlatformIO, dropping Arduino IDE support.
Hardware dependencies abstracted and injected to ease testing.
JSON data transport. Library reorganization.

### Added

- **PlatformIO build system** replacing and dropping the Arduino IDE.
- **Native unit test** environment using GoogleTest
- **CI**: Initial GitHub Actions workflow to build board's firmware
- **Board support**: Pimoroni Tiny 2040/2350,
  Seeed Studio XIAO 2040/2350,
  Raspberry Pi Pico 2W, with Pi debug probe variants
- **Data transport as JSON** over USB CDC serial, replacing YAML —
  message types: `pre_start`, `start`, `ab`, `end`
- **HID timing**: reports queue and ack timestamps per A→B transition
- **Refresh-rate sync**: first key queuing covers the monitor interval
- **Dependency injection**: injectable `Sensor`, `IKeyboard` interface,
  `BoardFake` for testing with fake clock
- **Platform abstraction layer** (`pal/`): `Board`, `RgbLed`,
  isolating Arduino/TinyUSB dependencies
- **Hardware metrics** reported as structured JSON over UART0
- **Debug builds** with Pi Debug Probe (CMSIS-DAP)
- License file and SPDX headers
- USB product name set to "Typing Latency Tester"

### Changed

- Firmware renamed from `typing_latency/` → `firmware/` → `tlt_firmware/`
- Libraries reorganized into `tlt_common/`, `tlt_micro/`, `tlt_native/`
- Keyboard merged into `Board`; sensor merged into `Board`
- Logging moved to ArduinoLog
- `Print&` used throughout for output destinations (CDC, UART)
- JSON data format field names changed to snake_case
- `Baseline` renamed from `Probe`
- Arduino namespace references removed; `SerialTinyUSB` used directly

### Fixed

- Static `keycode[]` for HID (was incorrectly local)
- `snprintf` format specifier mismatches
- TinyUSB flush before message sends
- Elapsed time offset calculation corrected to reduce drift


## [v0.1.0-alpha.4] — 2025-11-17

Migrate to TinyUSB for USB keyboard and serial. Last version before
PlatformIO adoption.

### Added

- TinyUSB-based USB HID keyboard and CDC serial
- Histogram of latencies output to user and serial
- `drag3` typing pattern
- `hash3` pattern for easier contrast detection
- Secondary button to cycle through patterns
- `PatternList` managing multiple patterns
- `own::expected` error type (no `<exception>` dependency)
- RGB status indicator and serial wait timer
- Multi-transition measurement (five A→B transitions)
- Over-sampling with median for noise reduction
- SparkFun Pro Micro RP2040 board config
- Pi Pico 2 configuration
- USB HID boot protocol option
- AUnit testing framework
- `Millisecond` and `Microsecond` strong types
- `KeyDelta` class for key sequence validation

### Changed

- Keyboard implementation switched from Arduino to TinyUSB
- Pins shifted to QT Py M0 microcontroller
- C++ files moved into `src/`
- Full clang-format pass (Google style base)
- Patterns defined by `Key` vectors instead of procedural code
- Board config moved to separate header
- Probing uses `SampleBurstArray` for reduced noise
- `Pattern` converted to struct; `PatternList` uses vector construction

### Fixed

- Cursor movement for delete corrected to zero
- Status messages sent to keyboard, not serial
- `snprintf` type mismatches
- `our::expected` placed in top namespace
- Light-to-dark A→B transition handling


## [v0.1.0-alpha.3] — 2025-09-22

Stable final-brightness detection

### Added

- Block and underline cursor typing patterns
- Stable brightness requirement before accepting final reading

### Changed

- `Probe` refactored to accept a `Pattern`
- `MinMax.Overlap` comparison operator cleaned up


## [v0.1.0-alpha.2] — 2025-09-18

Pattern abstraction

### Added

- Wider character pattern for wiping a line area

### Changed

- `Pattern` generalized to handle arbitrary A-to-B typing sequences
- Logging helpers refactored in main loop


## [v0.1.0-alpha.1] — 2025-09-15

First working version. Detects ambient light, types characters,
and measures brightness change timing.

### Added

- Light sensor detection and clock-based timing
- Character selection by greatest brightness change from cursor
- Basic string construction for typing patterns
