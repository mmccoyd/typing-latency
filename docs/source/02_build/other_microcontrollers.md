# Other microcontroller boards

RP2350 and RP2040 microcontroller boards similar to the recommended
ones should be easy to adapt to if they're supported by
earlephilhower's C++ framework
[arduino-pico core](https://github.com/earlephilhower/arduino-pico).
For how to adapt to them,
see [Adapting to other boards](./others.md).

## Beyond RP2350/RP2040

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
