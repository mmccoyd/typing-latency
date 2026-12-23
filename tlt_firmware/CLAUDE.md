# Firmware

Embedded C++23 for RP2040/RP2350 boards. PlatformIO project.
Streams concatenated JSON test results over USB CDC serial.

## Library layout

```
lib/
  tlt_common/    Platform-independent core logic
  tlt_device/    Arduino/RP2040 device-specific code (main entry point)
  tlt_native/    Native host stubs for unit testing
  tlt_native_arduino/    Fakes of some Arduino libs to simplify testing
```

### `tlt_common/src/`

| Path | Purpose |
|---|---|
| `config.h` | Test parameters (subintervals, passes, Hz options) |
| `data_types.h` | `RawBright` and `CleanedBright` strong types; chrono `Milliseconds`/`Microseconds` clock readings and 32-bit `SpanMs`/`SpanUs` distances |
| `sampler.{h,cpp}` | Core `Sampler` class — runs AB transition timing loop |
| `baseline.{h,cpp}` | Establishes A/B brightness baseline ranges before timing |
| `report/` | Builds and sends JSON report documents over serial |
| `benchmark/`   | Boot timings checking the code fits the compute budget: board, `ReduceMs`, synthetic |
| `pattern/` | Key sequence patterns used for typing during tests |
| `pal/` | Platform abstraction: `board.h`, `print.h`, `rgb_led.h` |
| `system/` | Free memory utility |
| `refresh/` | Monitor refresh: `RefreshModel` entry point over the `RefreshLattice`, crossing window, and fit; `RefreshDelay` scheduling; `UserHzSelection` selection |
| `sample/` | Sampling: `SampleArray`, `Latency`, `ms_window`, `crossing_tracker`, `interpolate`, `Direction` and `MinMax` |
| `util/`   | `hid_times`, the keypress and ack times; `Ok`, a `std::expected` as a `std::optional` |


## Tech stack

- **Language**: C++23
- **Framework**: Arduino via earlephilhower `pico-core`
  (platform: `maxgerhardt/platform-raspberrypi`, pinned to a commit in
  `platformio.ini`, core: `earlephilhower`)
- **Build system**: PlatformIO
- **Key libraries**: Bounce2 (button debounce), ArduinoLog, TinyUSB
- **Error handling**: `std::expected`, no exceptions
- **Testing**: GoogleTest via `native_test` PlatformIO environment
- **Namespace**: `typing_latency_tester`

## Supported boards

| PlatformIO env | Board |
|---|---|
| `pimoroni_tiny2350` | Pimoroni Tiny 2350 (default) |
| `pimoroni_tiny2040` | Pimoroni Tiny 2040 |
| `rpipico2` | Raspberry Pi Pico 2 |
| `seeed_xiao_rp2040` | Seeed Studio XIAO RP2040 |
| `seeed_xiao_rp2350` | Seeed Studio XIAO RP2350 |
| `sparkfun_promicrorp2040` | SparkFun Pro Micro RP2040 |
| `adafruit_qtpy_rp2040` | Adafruit QT Py RP2040 |
| `native_main` | Host machine smoke test |
| `native_test` | Host machine (GoogleTest) |

Two debug variants (`pimoroni_tiny2040-debug` and `rpipico2-debug`)
use CMSIS-DAP via Pi Debug Probe.

## Clangd / IDE include paths

clangd reads one of two compile databases, which `.clangd` picks by path.
Neither is committed.

| Files | Database | Written by |
|---|---|---|
| `lib/tlt_device/`, `src/` | `.pio/tidy/pimoroni_tiny2350/` | `tidy.py`, when it checks a device file |
| Everything else | `compile_commands.json` | `pio run -e native_test --target compiledb` |

```bash
pio run -e native_test --target compiledb   # native
python3 tidy.py src/main.cpp                # device
```

Regenerate both whenever the environment or lib deps change.
Keep `compile_commands.json` native:
written for a board, it breaks clangd on the tests and `tlt_native`.

For the device files, clangd also needs
`--query-driver=**/arm-none-eabi-*` on its command line.
Without it, the standard headers, such as `<cstdint>`, aren't found.

## Commands

```bash
# Build (default: pimoroni_tiny2350)
pio run

# Build for a specific board
pio run -e rpipico2

# Upload
pio run -e pimoroni_tiny2040 --target upload

# Native unit tests on host
pio test -e native_test

# Debug build
pio run -e pimoroni_tiny2040-debug
```

## C++

How C++ is written here is in `CPP.md` beside this file:
the conventions for what a formatter or lint can't see,
and the doc comment shape.
Read it in full before writing, reviewing, or proposing any C++
in this directory, and again after a context compaction.
clang-format, cpplint, clang-tidy, and the compiler warnings are the floor.

Before presenting C++, run these from `tlt_firmware/`,
since no edit hook formats or lints a C++ file:

```bash
clang-format --dry-run -Werror <changed files>
uvx cpplint <changed files>
python3 tidy.py <changed .cpp files>
pio test -e native_test
pio run
```

`tidy.py` runs clang-tidy with the checks in `.clang-tidy`.
It has PlatformIO write the compile database each file needs,
native or device, under `.pio/tidy/`,
and leaves `compile_commands.json` alone.
With no files it checks every source file, in under a minute.
