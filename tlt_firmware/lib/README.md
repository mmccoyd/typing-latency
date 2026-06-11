# Library code

This `lib/` holds the firmware's own libraries
plus a third-party exception handling library.
`platformio.ini` decides which subset compiles for each environment.

## Libraries

-   `tlt_common/` — most of the code, compiled in every environment.
    Pure logic where possible; a handful of `.cpp` files use `#ifdef`
    for the Arduino vs. native backend split (see below).
-   `tlt_device/` — the device specific firmware. Holds `main`'s
    `typing_latency_tester.cpp` plus `board/` for the HID keyboard,
    CDC serial output, and UART debug log. Compiled only for the
    microcontroller environments.
-   `tlt_native/` — host-side stubs of the same `board/` interface,
    plus a snippet of TinyUSB `hid.h` for keycodes. Compiled only for
    `native_test`.
-   `tlt_native_arduino/` — fakes of the Arduino libraries that
    `tlt_common` includes (TinyUSB CDC, ArduinoLog, NeoPixel,
    `Print`), so the native build can link without an Arduino core.
    Compiled only for `native_test`.
-   `tl-expected/` — third-party `tl::expected<T, E>` headers
    for error propagation without exceptions.

## Arduino vs native split

The Arduino device and the test-host machine see different
implementations in two ways.

Fully split between `tlt_device` and `tlt_native`:

-   `board/board.{cpp,h}` — Serial and HID keyboard output on the
    device; stubs on the host.

Conditional inside `tlt_common`, via `#ifdef`s in the `.cpp`:

-   For backend differences:
    -   `pal/rgb_led.cpp` (NeoPixel vs nothing)
    -   `system/free_memory.cpp` (Arduino vs native heap inspection)
-   For where the TinyUSB keycode include lives:
    -   `pattern/key.cpp`
    -   `pattern/pattern_list.cpp`

Which side of the split a file lands on is determined by the
environment selected in `platformio.ini`, not by the including
source file.

