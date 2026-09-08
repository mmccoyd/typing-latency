<!-- vale Google.Headings = NO -->

# QT Py RP2040

<!-- vale Google.Headings = YES -->

```{image} /_static/building/qt_py_2040.jpeg
:class: dark-light
:width: 300px
:align: center
:alt: The breadboard fully wired.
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

-   [Guide][QT Py RP2040 guide]
-   [Pinout][QT Py RP2040 pinout]


## Wiring

The QT Py can use the same physical wiring layout as the XIAO boards,
though the internal 2040 pins used differ.

<!-- vale Google.Ordinal = NO -->

-   Left:
    -   Analog A2: 3rd pin down, sensor return lead (short)
-   Right:
    -   Ground: 2nd pin down
    -   Power 3V: 3rd pin down, sensor power lead (long)
    -   Button @ MO: 4th pin down, Third button
    -   Button @ MI: 5th pin down, Main button
    -   Button @ SCK: 6th pin down, Second button

## Shops

-   [Adafruit][QT Py RP2040]
-   [DigiKey]

[QT Py RP2040 guide]: https://learn.adafruit.com/adafruit-qt-py-2040/overview
[QT Py RP2040 pinout]: https://learn.adafruit.com/adafruit-qt-py-2040/pinouts

[DigiKey]: https://www.digikey.com/en/products/detail/adafruit-industries-llc/4900/16680568
[QT Py RP2040]: https://www.adafruit.com/product/4900
