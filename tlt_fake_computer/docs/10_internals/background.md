# Implementation background

Useful information for the implementation.

## LED display

The fake display is a separate through-hole LED on the breadboard,
driven from GP7 and active high, turned on when the pin is high.
A separate LED can sit right against the tester's sensor,
which is more difficult with the Tiny 2040's on-board RGB LED.

The on-board LED is wired as Red: 18, Green: 19, and Blue: 20,
each active low, turned on when the pin is low.
