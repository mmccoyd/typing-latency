# Pico 2

```{image} /_static/build/pi_pico_wired_large.png
:class: dark-light
:width: 500px
:align: center
:alt: The breadboard fully wired.
```

The [Raspberry Pi Pico 2] are a larger board
with a micro-USB connector.
Their buck boost switching power supply (RT6150B-33GQW)
is more efficient, but creates more signal noise.
For more information and the pinout,
see the [series documentation][Pi Pico docs].

For embedded development,
the Pico 2 has through-hole pins to add a debug SDW header.



## Wiring

On the left side, the buttons go between :

-   Button three: `GP4` (row 6) to ground (row 8)
-   Button two: `GP8` (row 11) to ground (row 13)
-   Button main: `GP15` (row 20) to ground (row 18)


The wires and rows on the right connect:

-   Power 3.3 volts (row 5) to 
    row 27 for the plug and wire to the photo transistor power lead (long). 
-   Row 26 joins:
    -   The plug and wire from the photo transistor return lead (short),
    -   To the analog input `ADC1` (row 9), and
    -   One end of the resistor.
-   Row 22 links the other end of the resistor to the ADC specific ground
    (row 8).
-   Button reset: Run/reset (row 11) to ground (row 13).

## Shops

Pre-soldered:
    [Raspberry Pi][Raspberry Pi Pico 2],
    [Adafruit][Adafruit Pi Pico 2W pre-soldered].

If getting a board that you need to solder on the headers
yourself,
you typically need to order two 1x20 headers as well.

[Raspberry Pi Pico 2]: https://www.raspberrypi.com/products/raspberry-pi-pico-2/
[Pi Pico docs]:
https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html
[Adafruit Pi Pico 2W pre-soldered]: https://www.adafruit.com/product/6315


