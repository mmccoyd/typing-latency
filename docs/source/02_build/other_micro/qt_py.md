<!-- vale Google.Headings = NO -->

# QT Py RP2040

<!-- vale Google.Headings = YES -->

```{image} /_static/building/qt_py_2040.jpeg
---
class: dark-light
width: 300px
align: center
alt: >-
  The Adafruit QT Py RP2040 sits across the center channel of a
  quarter-size breadboard, USB connector at the top, with three buttons
  down the right side. The analog wires run in the outer two columns on
  the left and the outer column on the right, to one row above the
  resistor. The power wire runs from inside the buttons on the right
  across to above the resistor on the left. The ground wires run from
  outside the buttons at the top to inside them at the resistor. The
  resistor lies five rows below the board pins, spanning from the left
  side to the right.
---
```

The QT Py RP2040 has the same pin layout as the XIAO
but with good buttons and pin labels, more flash memory,
and a STEMMA QT connector.
The latter two don't matter for the latency tester,
but are good for broader usability.

For embedded development,
the QT Py RP2040 doesn't provide access to the SWD pins
on the processor.


## Board specs and pinout

-   [Guide][QT Py RP2040 guide] and [pinout][QT Py RP2040 pinout]

## Wiring

The QT Py can use the same physical wiring layout as the XIAO boards,
though the internal 2040 pins used differ.

<!-- vale Google.Ordinal = NO -->

-   Left:
    -   Sensor: `A2` 3rd pin down, sensor return lead (short)
-   Right:
    -   Ground: `GND` 2nd pin down
    -   Power: `3V` 3rd pin down, sensor power lead (long)
    -   **Hz** button: `MO` 4th pin down, to GND two pins above
    -   **Test** button: `MI` 5th pin down
    -   **Pattern** button: `SCK` 6th pin down

For UART debug log monitoring, if you want it:

-   Transmit: `A1` 2nd pin on the left, `TX0`, at 921,600 baud
-   Ground: `GND` 2nd pin on the right.

## Shops

-   [Adafruit][QT Py RP2040]
-   [DigiKey]

[QT Py RP2040 guide]: https://learn.adafruit.com/adafruit-qt-py-2040/overview
[QT Py RP2040 pinout]: https://learn.adafruit.com/adafruit-qt-py-2040/pinouts

[DigiKey]: https://www.digikey.com/en/products/detail/adafruit-industries-llc/4900/16680568
[QT Py RP2040]: https://www.adafruit.com/product/4900
