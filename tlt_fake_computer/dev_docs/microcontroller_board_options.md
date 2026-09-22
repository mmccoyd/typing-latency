# Microcontroller board options

## For a UART forwarding plan

### RP2040

RP2040 has more mature `embassy-rp` support for host USB.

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

