<!-- vale Google.Headings = NO -->

# Pro Micro RP2040

<!-- vale Google.Headings = YES -->

```{image} /_static/building/pro_micro_rp2040.jpeg
---
class: dark-light
width: 400px
align: center
alt: >-
  The SparkFun Pro Micro RP2040 sits across the center channel of a
  half-size breadboard with printed row numbers. One button is in the
  leftmost column, spanning from ground to one row above the board pins,
  and the resistor stands vertically in the innermost left column just
  below the board. On the left, the ground wire runs down the middle
  column, the analog wire runs down to the outer column at its lower end,
  and the power wire runs beside it to the row below the resistor. On the
  right, ground wires run out to the side ground rail and back in to two
  buttons near the bottom of the board, in the second column in from the
  edge, with their analog wires running back up from their inner sides to
  the board pins. A third button is in the rightmost column, spanning its
  analog and ground pins.
---
```

This [SparkFun]
board is popular with keyboard enthusiasts
for creating real keyboards to type on.
It creates a nice clean sensor signal
and appears to use an LDO linear power regulator.

Similar Pro Micro footprint 2040 or 2350 variants from other companies
likely work just as well, but haven't been tested.

For embedded development,
the Pro Micro RP2040 has solder pads on the back for debug SWD wires.

## Board specs and pinout

-   [Guide](
https://learn.sparkfun.com/tutorials/pro-micro-rp2040-hookup-guide)
    and [pinout](
https://cdn.sparkfun.com/assets/e/2/7/6/b/ProMicroRP2040_Graphical_Datasheet.pdf)

## Wiring with components face down

This description is flipped left to right from the pinout diagram
linked above.
Many people with this board on hand likely have it from use in
a real keyboard,
where the headers are typically soldered on
with the component side facing down.

This face-down wiring isn't ideal for the tester,
as both the Reset and `BOOTSEL` buttons face the breadboard.
Reset gets a button on the breadboard,
as there's a Reset pin that can be wired.
But the `BOOTSEL` button has no accessible pin.

To reflash with the `BOOTSEL` button:

1.  Remove the Pro Micro from the breadboard.
1.  Hold the `BOOTSEL` button down
    while connecting to the computer
    (the button is next to the numbered pins).
1.  [Flash the firmware](../firmware.md).
1.  Reinsert the Pro Micro into the breadboard.

When inserting into the breadboard,
put the first row of Pro Micro pins (RAW and TX)
in the second row of the breadboard.
Leave three columns empty on the left and two empty on the right.
That makes it a little easier to unplug the USB cable.
If the Pro Micro headers are soldered for mounting face down,
leaving the top row free also allows that row to be used
to wire the needed reset button.

<!-- vale Google.Ordinal = NO -->

-   Left:
    -   Ground: `GND` 2nd pin down
    -   Reset: `RST` 3rd pin down, connect to ground via an extra button
    -   Power: `3V3` 4th pin down, Sensor power lead (long)
    -   Sensor: `A0` 8th pin down, Sensor return lead (short)
-   Right:
    -   Ground: `GND` 3rd pin down
    -   **Hz** button: `3` 6th pin down
    -   **Pattern** button: `7` 10th pin down
    -   **Test** button: `9` 12th (last) pin down

For UART debug log monitoring, if you want it:

-   Transmit: `TX` 1st pin on the right, `TX0`, at 921,600 baud
-   Ground: `GND` 3rd or 4th pin on the right.

## Shops

-   [SparkFun]
-   [DigiKey]


[SparkFun]: https://www.sparkfun.com/sparkfun-pro-micro-rp2040.html
[DigiKey]:
    https://www.digikey.com/en/products/detail/sparkfun-electronics/18288/15216111
