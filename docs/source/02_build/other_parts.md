# Other parts

<!-- spellchecker:ignore protoboards  -->

Here is a bit more discussion of the parts and some other part options,
    following the order in the example no-solder parts list.

## Core parts

### Light sensor and shield

You want a phototransistor for good response time,
not the older and slower CdS photoresistor.
Likely any visible-light phototransistor is fine,
short of needing expert-level sensor performance.
A cylindrical sensor that heat-shrink tubing fits over makes
    creating the light shield much easier.

We've used the HW5P-1 phototransistor with a 2 μs rise and fall time.
It has a nice response time,
but any sub-millisecond response would likely work fine,
though it does add a small amount to the latency.
The faster photodiodes are much faster than needed.

For the light shield,
heat shrink tubing is the tidiest way to limit the area the sensor measures,
    but some tape also works.
You need the size of tubing that shrinks nicely over your sensor.
Smaller sizes that shrink nicely over the sensor leads or over
the wiring connectors below are also handy.

### Resistor to ground

A resistor from sensor to ground is needed,
somewhere between 20 and 100 kΩ.
47 kΩ has worked well.
A 10 kΩ trim potentiometer can be used to see the effect
of the resistor.

If your sensor is on a breakout that already includes a resistor,
you would need three wires from the sensor to the main breadboard
and wouldn't need an extra resistor.

### Microcontroller

The microcontroller needs to have
native USB support with a 1 kHz (full-speed) USB polling rate.
We use the
[arduino-pico core](https://github.com/earlephilhower/arduino-pico)
which limits choices to RP2040 and RP2350 boards.

A microcontroller with a USB-C connector is nice for using any recent
data cable lying about.

PlatformIO would need to be told to target
the board you choose, after loading any extra hardware definition files for it
and adjusting pin assignments as needed.

For a more detailed discussion, see <project:other_microcontrollers.md>.

### USB cable to computer

You need a USB data cable, not a power-only one.

[ALS-PT19]: https://www.adafruit.com/product/2748
[HW5P-1]: https://www.adafruit.com/product/2831

[QT Py RP2040]: https://www.adafruit.com/product/4900
[AdaFruit Feather M0 Express]: https://www.adafruit.com/product/3403
[AdaFruit Feather RP2040]: https://www.adafruit.com/product/4884

## Wires and such

### Wires from sensor to main breadboard

Any way of routing power to the sensor and the sensor return back to the
mainboard is fine.

Using heat shrink tubing to
join together pairs of the jumper wires in the example setup has
been the most useful.
Those pairs can then be chained together to whatever length is needed.

A more permanent wiring might use a 2-pin 3.5 mm spaced terminal block
such as the [Adafruit: terminal block pack].

[Adafruit: terminal block pack]: https://www.adafruit.com/product/724

### Main breadboard and wires

For most of the recommended boards, a tiny quarter-size breadboard is great.
For the Pico and Pro Micro, a half-size breadboard is needed.

Solid-core 22 AWG wire is the default for the on-breadboard wiring.

### Buttons

The typical small tactile switches at Adafruit and SparkFun have short legs
best suited for soldered protoboards.
They work passably on a breadboard if you straighten the legs.
Their thin leg cross-section aligns with the long axis of the breadboard's
clamp springs.
Standard four-leg buttons can be less suitable as their full leg width
sits poorly in the holes and pops out easily.
The large-button options linked below have cylindrical pin legs and
fit breadboards well.

Some large button options with longer legs are available at
[DigiKey](https://www.digikey.com/en/products/filter/tactile-switches/197?s=N4IgjCBcoGwJxVAYygMwIYBsDOBTANCAPZQDaIALGGABxwDsIAuoQA4AuUIAyuwE4BLAHYBzEAF9CAWgBMiECkj8ArgWJkQAVmaSQU7dAVoseQiUjk5TcbrkWQ7dEnYDMuHUA)
or
[Amazon](https://www.amazon.com/BOJACK-Tactile-Pushbutton-Switches-Momentary/dp/B07ZN1N299).

Tapping bare wires together to close the button circuit also works if needed.
