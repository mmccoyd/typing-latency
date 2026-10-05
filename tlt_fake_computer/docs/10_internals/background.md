# Implementation background

Useful information for the implementation.

## LED display

The fake display is a separate through-hole LED on the breadboard,
driven from GP15 and active high, turned on when the pin is high.
A separate LED can sit right against the tester's sensor,
which is more difficult with an LED on the board.

The on-board LED of the spec is an RGB NeoPixel breakout on GP16,
as neither Pico 2 has an RGB LED;
see [Status LED breakout](#status-led).
