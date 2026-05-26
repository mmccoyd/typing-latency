# Changelog

All notable changes to the Typing Latency Tester project.


## [v0.1.0-alpha.6] — 2026-03-18

The first version that is fairly polished for the user.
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
