# Firmware

Embedded C++17 for RP2040/RP2350 boards. PlatformIO project.
Streams concatenated JSON test results over USB CDC serial.

## Library layout

```
lib/
  tlt_common/    Platform-independent core logic
  tlt_device/    Arduino/RP2040 device-specific code (main entry point)
  tlt_native/    Native host stubs for unit testing
  tlt_native_arduino/    Fakes of some Arduino libs to simplify testing
  tl-expected/   Third-party: tl::expected error handling
```

### `tlt_common/src/`

| Path | Purpose |
|---|---|
| `config.h` | Board pin assignments, test parameters (sub-intervals, passes, Hz options) |
| `data_types.h` | `Brightness` strong type, `Milliseconds`/`Microseconds` chrono aliases |
| `sampler.cpp/h` | Core `Sampler` class — runs AB transition timing loop |
| `baseline.cpp/h` | Establishes A/B brightness baseline ranges before timing |
| `report/` | Builds and sends JSON report documents over serial |
| `pattern/` | Key sequence patterns used for typing during tests |
| `pal/` | Platform abstraction: `board.h`, `print.h`, `rgb_led.cpp/h` |
| `system/` | Error handling (`error_out`) and free memory utilities |

## Tech stack

- **Language**: C++17
- **Framework**: Arduino via earlephilhower `pico-core`
  (platform: `maxgerhardt/platform-raspberrypi`, core: `earlephilhower`)
- **Build system**: PlatformIO
- **Key libraries**: Bounce2 (button debounce), ArduinoLog, TinyUSB,
  `tl::expected` (error handling)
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
| `native_test` | Host machine (GoogleTest) |

Debug variants (`-debug` suffix) use CMSIS-DAP via Pi Debug Probe.

## Clangd / IDE include paths

`compile_commands.json` is not committed. Without it, clangd falls back to
`.clangd`, which is configured for native mode with hardcoded include paths.
This works in the dev container for editing `tlt_common` and `tlt_native` code.

To get full Arduino-mode clangd support (on a machine with PlatformIO):

```bash
pio run -e native_test --target compiledb   # native (fast)
pio run -e pimoroni_tiny2040 --target compiledb  # Arduino (requires toolchain)
```

Regenerate whenever the environment or lib deps change.

### Symptom: only same-file references in the container

If VSCode is attached to the dev container and "Find All References"
returns only hits in the open file's own `.h`/`.cpp`, the cause is
almost always a `compile_commands.json` generated on the host: the
toolchain and framework paths embedded in each entry
(`/home/<host-user>/.platformio/...`) don't exist inside the container,
so clangd silently fails to parse most TUs and the project index stays
empty. Fix by regenerating from inside the container so paths resolve
container-side:

```bash
cd tlt_firmware
pio run -e native_test --target compiledb
```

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

## Code style

- `-Wall` enabled; `-Wextra` disabled (triggers on third-party headers)
- `cpplint` enforced (see `CPPLINT.cfg` in `tlt_firmware/`)
- `constexpr` and strong types preferred (`Brightness`, chrono duration aliases)
- `tl::expected<T, E>` for error propagation — no exceptions
- All boards share `tlt_common`; board-specific code stays in `tlt_device`
- Pin assignments and test parameters live in `config.h`
