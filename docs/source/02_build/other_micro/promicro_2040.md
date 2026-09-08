<!-- vale Google.Headings = NO -->

# Pro Micro RP2040

<!-- vale Google.Headings = YES -->

```{image} /_static/building/pro_micro_rp2040.jpeg
:class: dark-light
:width: 400px
:align: center
:alt: The breadboard fully wired.
```

This [SparkFun](
https://www.sparkfun.com/sparkfun-pro-micro-rp2040.html)
board is popular with keyboard enthusiasts
for creating real keyboards to type on.
It creates a nice clean sensor signal
and appears to use an LDO linear power regulator.

Similar Pro Micro footprint 2040 variants from other companies likely work
just as well, but haven't been tested.

For embedded development,
the Pro Micro RP2040 has solder pads on the back for debug SWD wires.

## Board specs and pinout

-   [Guide](
https://learn.sparkfun.com/tutorials/pro-micro-rp2040-hookup-guide)
-   [Pinout](
https://cdn.sparkfun.com/assets/e/2/7/6/b/ProMicroRP2040_Graphical_Datasheet.pdf)

## Wiring

This description is flipped left to right from the pinout diagram
linked above,
as the board's common use in real keyboards
typically solders its headers for use with the component side facing down.
Using it with components face down for the tester
means a reset button is needed,
and the boot button is no longer accessible once
in the breadboard.

When inserting into the breadboard,
put the first row of Pro Micro pins (RAW and TX)
in the second row of the breadboard.
That makes it a little easier to unplug the USB cable.
If the Pro Micro headers are soldered for mounting face down,
leaving the top row free also allows that row to be used
to wire the needed reset button.

<!-- vale Google.Ordinal = NO -->

-   Left:
    -   Ground: 2nd pin down
    -   Reset: 3rd pin down, connect to ground via an extra button
    -   Power 3v: 4th pin down
    -   Analog A0: 8th pin down
-   Right:
    -   Ground: 3rd pin down
    -   Button GP3: 6th pin down, Third button
    -   Button GP7: 10th pin down, Second button
    -   Button GP9: 12th (last) pin down, Main button

