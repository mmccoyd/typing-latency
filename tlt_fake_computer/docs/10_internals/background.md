# Implementation background

Useful information for the implementation.

## LED display

The fake display is a separate through-hole LED on the breadboard,
driven from GP15 and active high, turned on when the pin is high.
A separate LED can sit right against the tester's sensor,
which is more difficult with an LED on the board.

## Status LED

The status LED of the spec is an RGB NeoPixel breakout on GP16,
as neither Pico 2 has an RGB LED;
the part and wiring are under [Status LED breakout](#status-led).

-   The breakout carries one WS2812B, a 5050 RGB LED with its driver
    in the package, taking one serial data line.
-   `embassy-rp` ships the driver, `pio_programs::ws2812`:
    one PIO state machine clocks the bits out and one DMA channel
    feeds it, so a color write costs the executor nothing.
-   Its color type is `RGB8` from `smart-leds-trait`,
    a dependency `embassy-rp` already carries,
    with a `const fn new(r, g, b)` for the status colors.
-   The WS2812B wants its bytes in GRB order, the driver's default.
