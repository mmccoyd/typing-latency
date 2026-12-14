# Pico 2

```{image} /_static/building/pi_pico_2.jpeg
---
class: dark-light
width: 400px
align: center
alt: >-
  The Raspberry Pi Pico 2 sits across the center channel of a half-size
  breadboard with printed row numbers, micro-USB connector at the top.
  Three buttons are in the leftmost column and one is in the rightmost,
  each spanning from its analog row to its ground row. One power wire runs
  out to the right-hand power rail near the top of the board, and another
  comes back in from that rail one row below the lower end of the
  resistor. The resistor stands vertically in the first column right of
  the center channel. The ground and analog wires route down outside the
  right-hand button column.
---
```

The [Raspberry Pi Pico 2] is a larger RP2350 board
with a micro-USB connector.
Its buck-boost switching power supply (`RT6150B-33GQW`)
is more efficient, but creates more signal noise.

For embedded development,
the Pico 2 has through-hole pins or a connector for the debug SWD.
The similar [Pimoroni Pico Plus 2] is another option,
but we've not tested it and it would need a board
[profile added](../others.md) and uses the RP2350B 80-pin QFN-80 package.

## Board specs and pinout

-   [Pico 2 series][Pi Pico docs]
    and [pinouts](
    https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html#layouts)

## Wiring

Insert the microcontroller into the breadboard
with the breadboard's row one away from you and
with the USB port pointing up and away from you
along the breadboard center line.
Position the microcontroller so that its top pins
are in the breadboard's row one,
with two empty columns on either side.

The Pico has no pin labels on top,
so these name each pin by its breadboard row and GP number.

-   Left, each button spanning from its pin row to a ground row:
    -   **Hz** button: row 6 `GP4`, to ground row 8
    -   **Pattern** button: row 11 `GP8`, to ground row 13
    -   **Test** button: row 20 `GP15`, to ground row 18
-   Right:
    -   Power: row 5 `3V3`, wired to row 27 for the sensor power
        lead (long)
    -   Sensor: row 9 `GP27` ADC1, wired to row 26, which joins the
        sensor return lead (short) and one end of the resistor
    -   Ground: row 8 `AGND`, wired to row 22, the resistor's other end
    -   Reset button: row 11 `RUN`, to ground row 13

For UART debug log monitoring, if you want it:

-   Transmit: row 1 `GP0` on the left, `TX0`, at 921,600 baud
-   Ground: row 3 `GND` on the left.

## Shops

Pre-soldered:
    [Raspberry Pi][Raspberry Pi Pico 2],
    [Adafruit][Adafruit Pi Pico 2 pre-soldered].

If getting a board that you need to solder on the headers
yourself,
you typically need to order two `1x20` headers as well.

[Raspberry Pi Pico 2]: https://www.raspberrypi.com/products/raspberry-pi-pico-2/
[Pi Pico docs]:
https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html
[Adafruit Pi Pico 2 pre-soldered]: https://www.adafruit.com/product/6328
[Pimoroni Pico Plus 2]: https://shop.pimoroni.com/en-us/products/pimoroni-pico-plus-2
