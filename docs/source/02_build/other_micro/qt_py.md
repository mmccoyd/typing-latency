# QT Py 2040

```{image} /_static/build/qt_py_wired.png
:class: dark-light
:width: 500px
:align: center
:alt: The breadboard fully wired.
```

-   [QT Py RP2040]  USB-C \$10  Tiny. 
[Guide][QT Py RP2040 guide] and [Pinout][QT Py RP2040 pinout].

The embedded development,
the QT Py 2040 doesn't provide access to the SWD pins
on the processor.


## Schematic


## Wiring

Insert the micro controller into the breadboard
with the USB port pointing up and away from you
along the breadboard center line.
Position the microcontroller so that there is exactly
one row of breadboard pins
left unused just under the USB connector.
That will give an easier experience for plugging and unplugging
the USB cable.

With the USB port pointing up and away from you,
leave three columns free to the right of the microcontroller
and two columns free to its left.


The wires need to connect

-   Power (3.3v) to the photo transistor power lead (long)
-   The photo transistor return lead (short) to
    -   The analog input `pin A3` and
    -   The resistor
-   The resistor's other end to ground
-   The main button between the general purpose IO `pin 7 (RX)` and ground.
-   The second button between the general purpose IO `pin 9 (MI)` and ground.


[QT Py RP2040]: https://www.adafruit.com/product/4900
[QT Py RP2040 guide]: https://learn.adafruit.com/adafruit-qt-py-2040/overview
[QT Py RP2040 pinout]: https://learn.adafruit.com/adafruit-qt-py-2040/pinouts
