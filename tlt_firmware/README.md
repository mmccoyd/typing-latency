# Firmware for the tester microcontroller

Embedded C++23 for RP2040 and RP2350 boards, built with PlatformIO.
The firmware enumerates as a USB HID keyboard,
types and deletes test characters in the user's editor or text field,
samples brightness with a light sensor,
and streams JSON results over a second USB CDC serial
port at 115200 baud.

## Adapting to a new board

Most adaptations to a new board only edit two blocks: the
`[env:my_*]` template in `platformio.ini` and the matching `my_*`
`#ifdef` block in `lib/tlt_device/src/board/pins.h`.
The user docs at
[`docs/source/02_build/others.md`](../docs/source/02_build/others.md)
walk through that with a GitHub Actions build path that needs no
local toolchain.

## Related documents

-   [`README_DEV.md`](README_DEV.md) — host PlatformIO setup,
    common commands, and clangd notes.
-   [`dev_docs/firmware_in_container.md`](dev_docs/firmware_in_container.md)
    — building inside the development container, flashing on the host.
-   [`CLAUDE.md`](CLAUDE.md) — library layout, supported boards,
    and the full env list.
-   [`limitations.md`](limitations.md) — a brief list of some shortfalls.

## Libraries used

-   [Adafruit TinyUSB](https://github.com/adafruit/Adafruit_TinyUSB_Arduino)
    — core communication from keyboard to host: USB HID keyboard for typing
    and CDC serial for sending result to the computer.
-   [ArduinoLog](https://github.com/thijse/Arduino-Log) — serial
    UART logging for debug.
-   [Bounce2](https://github.com/thomasfredericks/Bounce2) — button
    debouncing.
-   [`tl::expected`](https://github.com/TartanLlama/expected) —
    error propagation without exceptions.
-   [GoogleTest](https://github.com/google/googletest) — native
    unit tests in `test/`, run via `pio test -e native_test`.

C++23 throughout, as the earlephilhower arduino-pico core defaults
to it.
