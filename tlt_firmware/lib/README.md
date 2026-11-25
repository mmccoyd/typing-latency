# Library code

`lib/` holds the firmware's own libraries
plus a third-party error handling library.
`platformio.ini` decides which library subset compiles for each environment.

It's most of the firmware;
only the tests and a thin wrapper Arduino sketch exist outside it.

## Libraries

The core

-   `tlt_common/`:
    Most of the code, compiled in every environment.
    Pure logic where possible; a handful of `.cpp` files use `#ifdef`
    for the Arduino vs. native backend split (see below).

The two routes to building the core

-   `tlt_device/`:
    The firmware's top level code, backed by Arduino device access.
    Holds `main`'s `typing_latency_tester.cpp`
    plus Arduino backed: `board/` for the HID keyboard and status LED,
    `adc/` reading the sensor,
    CDC serial output, and UART debug log.
    It's wrapped by the thin top-level Arduino `main.cpp` sketch.
    Compiled only for the microcontroller environments.
-   `tlt_native/`:
    Needed files for the testing code to build the common code,
    and as a standalone compile check for it.
    Host-side stubs of the same `board/` interface,
    plus a snippet of TinyUSB `hid.h` for keycodes.
    Compiled only for native environments.

Helper libraries

-   `tlt_native_arduino/`:
    Fakes of the Arduino libraries that
    `tlt_common` includes (TinyUSB CDC, ArduinoLog, NeoPixel)
    plus `Print` (the base class for the fake CDC),
    so the native build can link without an Arduino core.
    Compiled only for native environments.
-   `tl-expected/`:
    Third-party `tl::expected<T, E>` headers
    for error propagation without exceptions.

## Arduino versus native split

The Arduino device and the test-host machine see
implementations that differ in three ways.

Fully split with the platform abstraction layer (PAL)
between `tlt_device` and `tlt_native`:

-   `board/board.{cpp,h}`: HID keyboard, `CopyReads` for brightness,
    and time on the device;
    stubs on the host as tests need.
    `tlt_common` calls through the abstract `Board` in `pal/board.h`,
    so the environment picks which library supplies the concrete class.
-   `board/print_impl.{cpp,h}`: Serial on the device;
    none for the host, `TltPrint` subclasses instead.
-   `board/rgb_led.cpp`: status LED on the device if it has one;
    no-op calls on the host.

Arduino's include name,
but resolved to the `tlt_native_arduino` fake on the host:

-   `<ArduinoLog.h>`: by `baseline.cpp`, `sampler.cpp`, and
    `sample/sample_array.cpp`
-   `<Adafruit_USBD_CDC.h>`: by `system/error_out.cpp`, the one place
    `tlt_common` uses `SerialTinyUSB` directly

Conditional inside `tlt_common`, via `#ifdef`:

-   For backend differences:
    -   `system/free_memory.cpp` (Arduino vs native heap inspection)
-   For where the TinyUSB keycode include lives:
    -   `pattern/key.cpp`
    -   `pattern/pattern_list.cpp`
-   To define board name and pins in testing, `#ifndef ARDUINO`:
    -   `config.h`

Which side of the split a file lands on is determined by the
environment selected in `platformio.ini`, not by the including
source file.

## Platform specific interactions

The generic C++ part of the latency tester, `tlt_common`,
interacts with the hardware to

-   Type, over USB HID (via `pal/board` with real or fake keyboard)
-   Measure brightness
-   Get the time
-   Wait
-   Send the test data, over USB CDC Serial (via `SerialTinyUSB` or fake)
-   Log/Debug
    -   Log, via `ArduinoLog` (via `Serial1` or fake)
    -   Print, over UART (via `pal/print`
        with device `Serial1` or host `TltPrint` subclass)

In the `tlt_device` library, those are provided by the Arduino backed PAL.

In `tlt_native` and `tlt_native_arduino`, for unit testing,
the log/debug pair can be do-nothing implementations.

## Serial printing

We use serial for two things

-   CDC USB Serial to send the latency test data to the host.
-   UART Serial for logging and debugging.

### What Arduino defines

The `Print` class is Arduino's way to print,
with subclasses for various uses and backends.

Instances that `Arduino.h` declares, in the `-DUSE_TINYUSB` build:

That we use

-   `Serial`: USB CDC global, a `Adafruit_USBD_CDC` from Adafruit TinyUSB.
-   `SerialTinyUSB`: TinyUSB macro alias for `Serial` for clarity.
-   `Serial1`: `UART0` as a `SerialUART` global, the debug log port.

That we don't use

-   `SerialSemi`: semihosting output over SWD, for a debug probe session.
-   `Serial2`: UART1 as a `SerialUART` global.

`SerialUSB`, the core's own CDC class and the class it uses for
`Serial`, is compiled out under `USE_TINYUSB`.

`Arduino.h` only declares those globals.
For TinyUSB, their definitions come from `Adafruit_TinyUSB_Arduino`,
a library bundled with the core,
which PlatformIO's dependency finder links only when a source
includes one of its headers.

Our use of the TinyUSB versions is triggered by includes for

-   `<Adafruit_TinyUSB.h>`: by `board/board.cpp` for the HID keyboard
-   `<Adafruit_USBD_CDC.h>`: by `typing_latency_tester.cpp`
    and `system/error_out.cpp`

Don't drop one of those includes as unused.
With no TinyUSB header included anywhere, the link fails on `Serial`,
and a build that doesn't reference the CDC flashes a board that never
enumerates.

### Log from ArduinoLog for UART debug info

The native build doesn't need a real Log instance,
just one that compiles.
Log is initialized only in `typing_latency_tester.cpp`,
and we use only a few of `ArduinoLog`'s methods.

Under Arduino,
Log is declared, as normal, as an instance of `Logging` in `ArduinoLog.h`.
The `ArduinoLog` library is listed as a dependency for our
Arduino build environments.

Under native, we define a `Logging` class in
`tlt_native_arduino/src/ArduinoLog` with the methods
we need, as no-ops,
and instantiate it as the global `Log`.
Our custom `tlt_native_arduino` is listed as a dependency for the
`native_test` environment.

### Print for UART and USB Serial

The common core never prints through the Arduino `Print` directly.
It prints through the `TltPrint` interface, defined in
`tlt_common/src/pal/print.h`,
so `tlt_common` call sites can compile for both builds.

Under Arduino,
`WrapArduinoPrint` in `print_impl.h` adapts any Arduino `Print&`
to `TltPrint`.
`typing_latency_tester.cpp` instantiates two of them:

-   `serial_cdc` around `SerialTinyUSB` (`Serial`) for results
-   `debug_uart` around `Serial1` for the UART debug log.

Under native,
each test case subclasses `TltPrint` with whatever it needs,
which could be:

-   Empty, if the test doesn't need the print results
-   Specialized, if it does,
    such as the `PrintCapture` in `test/pal/test_print/u64_test.cpp`.

### `Serial1` UART

The tester references `Serial1` in:

-   `typing_latency_tester`: `Serial1.begin(baud)` and `Log.begin(level, &Serial1)`
-   `typing_latency_tester`: `debug_uart` wraps `Serial1`, and
    `RunBootMetrics(board, debug_uart)` prints through it
-   Other places at times for debugging.

Native sends its prints through the abstracted `TltPrint`,
and it doesn't care what, if anything, backs the `TltPrint`.
So `Serial1` is used only within `tlt_device/`.

## Isolated library uses

-   `Adafruit_NeoPixel` is only used in `tlt_device`'s `board/rgb_led.cpp`
    and is `ifdef` guarded.
    So is that file's `<Arduino.h>`, for `analogWrite()` on the RGB LED pins.

-   The button library `Bounce2` is used by the thin main Arduino sketch
    `tlt_firmware/src/main.cpp`.
