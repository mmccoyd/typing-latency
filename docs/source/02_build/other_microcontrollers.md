# Microcontrollers and boards

The tester has focused on support for boards using
the Raspberry Pi RP2040 or RP2350 microcontrollers,
as they're capable, common, modest cost,
and have a solid C++ framework in earlephilhower's
[arduino-pico core](https://github.com/earlephilhower/arduino-pico).

## Recommended

For ease of building for those without soldering gear or skills,
we've focused on common boards that allow a no-solder build.
The tester has precompiled firmware for these boards,
which range in price from \$4 to \$12:


Boards that can be ordered with pre-soldered header pins.

-   [Tiny 2350 and 2040](./other_micro/tiny_2350.md)
    (very nice useful buttons and pin labels)
-   [XIAO RP2350 and RP2040](./other_micro/xiao_rp2350.md)
    (the lowest price and slightly smaller)
-   [Pico 2 2350](./other_micro/pico_2.md)
    (twice as large)

Boards that require soldering on the header pins.

-   [QT Py RP2040](./other_micro/qt_py.md)
    (XIAO format with STEMMA-QT connector and 8 MB flash)
-   [ProMicro RP2040](./other_micro/promicro_2040.md)
    (often used for custom enthusiast keyboards)

## Other similar boards

Other similar RP2040 or RP2350 boards should be easy to adapt to
if they're supported by the
[arduino-pico core](https://github.com/earlephilhower/arduino-pico).

## Would need work

SAMD21, SAMD51: These would need some library changes,
and the RP2040 and RP2350 are generally more capable.

STM32: Many of these would be well suited with firmware changes,
but we've not looked at them.

ESP32: These weren't looked at as they seem unnecessary for USB latency.

nRF52: We looked at one briefly for the Bluetooth, 
but have focused on the Raspberry Pi microcontrollers.

Teensy: The [Teensy 4.0](https://www.pjrc.com/store/teensy40.html)
is a very fast microcontroller which supports High Speed USB 2.0
with a shorter USB polling interval.
In most cases it would be massively overdoing things and 
wouldn't matter at all to the system latency results,
though it would be cool to see.
But the Adafruit_TinyUSB_Arduino library, that the tester uses,
doesn't work on it.
The underlying TinyUSB library does, but using it would require
reworking the USB parts.
Teensy's [guide](https://www.pjrc.com/teensy/td_download.html)
describes some details for possibly using it.


## Won't work

The older eight-bit AVR microcontrollers will not work with this firmware,
including the ProMicro boards that were common for custom keyboards.
