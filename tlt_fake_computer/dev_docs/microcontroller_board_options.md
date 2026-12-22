# Microcontroller board options

Microcontroller and board suitability for the fake computer
based on how the tester CDC is forwarded.

## For a UART forwarding plan

### RP2350

The fake uses a Raspberry Pi Pico 2 or Pico 2 W with headers.
`embassy-rp`'s host driver enumerated the tester on a Pico 2 W
on 2026-10-05, and the chip's compare-and-swap removes the
executor's and the log's critical sections.

### RP2040

The first board was a Pimoroni Tiny 2040.
`embassy-rp`'s host driver has one more example for the RP2040,
a host keyboard, but emulates in software the stop-on-NAK
the RP2350 has in hardware.

## For a two USB port plan

### RP2350

The `RP2350` can run dual device and host interfaces
if PIO is used for one of them.
It's a capable and common microcontroller of modest cost.

#### Board options

-   Pimoroni's Tiny 2350 is a good place to start.
-   Pimoroni's Pico Plus 2 adds a hardware debug connector.

For built-in connector hardware,
the Waveshare `RP2350-USB-A` is an option.

### RP2040

The RP2040 is capable as well,
but with lower speed and fewer PIO state machines.

For built-in connector hardware,
Adafruit Feather RP2040 with USB Host is an option.

