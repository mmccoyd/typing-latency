# Microcontrollers and boards

The tester has focused on support for boards using
the Raspberry Pi RP2040 or RP2350 microcontrollers,
as they're capable, common, and modest in cost,
with a solid C++ framework in earlephilhower's
[arduino-pico core](https://github.com/earlephilhower/arduino-pico).

## Recommended

To keep the tester accessible to those without soldering skills or gear,
it focuses on common boards that allow a no-solder build.
The tester has precompiled firmware for these boards,
which range in price from \$4 to \$12:

Boards that can be ordered with pre-soldered header pins:

-   [Tiny 2350 and 2040](./other_micro/tiny_2350.md)
    (very nice useful buttons and pin labels)
-   [Pico 2](./other_micro/pico_2.md)
    (RP2350, twice as large as the Tiny)
-   [XIAO RP2350 and RP2040](./other_micro/xiao_rp2350.md)
    (the lowest price, miniature buttons)

Boards that require soldering on the header pins:

-   [QT Py RP2040](./other_micro/qt_py.md)
    (XIAO format but good buttons and labels)
-   [Pro Micro RP2040](./other_micro/promicro_2040.md)
    (often used for custom enthusiast keyboards)

## Other similar boards

Other similar RP2040 or RP2350 boards should be easy to adapt to
if they're supported by the
[arduino-pico core](https://github.com/earlephilhower/arduino-pico).

## Would need work

<!-- vale Google.Colons = NO -->

Using a microcontroller beyond the RP2350 and RP2040 would need much more work.

SAMD21, SAMD51: These would need some library changes,
and the RP2040 and RP2350 are generally more capable.

STM32: Many of these would be well suited with firmware changes,
but we've not looked at any in detail.

ESP32: These weren't examined, as they seem unnecessary for USB latency.

nRF52: These would likely work well with effort,
and testing Bluetooth would be nice.
But the Raspberry Pi microcontrollers satisfy the core
USB base scenario more simply, and we're focused on the
computer-side latency, not the getting-to-the-computer latency.

Teensy: The [Teensy 4.0](https://www.pjrc.com/store/teensy40.html)
is a very fast microcontroller which supports High-Speed USB 2.0
with a shorter USB polling interval.
In most cases it would be massively overdoing things and
wouldn't matter at all to the system latency results,
though it would be interesting to see.
But the Adafruit_TinyUSB_Arduino library, which the tester uses,
doesn't work on it.
The underlying TinyUSB library does, but using it would require
reworking the USB parts.
Teensy's [guide](https://www.pjrc.com/teensy/td_download.html)
describes some details for possibly using it.


## Won't work

The older eight-bit AVR microcontrollers won't work with this firmware,
including the Pro Micro boards that were common for custom keyboards.
