# Internals

## Microcontroller

A Pimoroni Tiny 2040 is used as it has through-hole pins for the SWD
and the Tiny 2350 doesn't expose the SWD pins.

## LED display

The fake display is a separate through-hole LED on the breadboard,
driven from GP7 and active high, turned on when the pin is high.
A separate LED can sit right against the tester's sensor,
where the Tiny 2040's onboard RGB LED can't.

The on-board LED is wired as Red: 18, Green: 19, and Blue: 20,
each active low, turned on when the pin is low.

## General sketch

Of the hardware the 2040 has,
using the PIO to count down to and set the LED pin to high or low
seems the most robust option from interference from other processing.
The HID input reader can set the PIO input once the processing time
cutoff for the next refresh has passed.
A post refresh cleanup task can print details to SWD.

## Timing

When an LED update has been planned,
performing it at its planned timestamp
has the highest priority over other processing.

## Tests

The fake has a modest native test harness to check the basic build
and the features that can be tested on the development machine.

```{toctree}
:maxdepth: 2

background
architecture_rust
architecture_cpp
```
