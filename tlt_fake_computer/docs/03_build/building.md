# Building the breadboard

The fake is build around a Raspberry Pi Pico 2 with headers (RP2350),
an external LED, and a Raspberry Pi Debug Probe.

## Parts

-   Fake
    -   Raspberry Pi Pico 2 with headers.
    -   Power connector breakout: to power the fake and the tester.
    -   Breadboard: medium (30 rows).
    -   22 AWG wire solid core.
    -   RGB LED breakout for system status.
    -   Reset: reset button.
-   LED screen
    -   LED: 3 mm or 5 mm through-hole, diffused, single color.
        A colored LED rather than white avoids the phosphor's brief afterglow.
        Pick a color the tester's HW5P-1 sensor responds to well.
    -   Resistor: in series with the LED, to set its brightness.
        Higher, such as 100k Ω, produces a dimmer and more realistic screen.
    -   Heat shrink tube: black, to fit over the LED and the sensor together.
-   Raspberry Pi Debug Probe: for UART and flashing
        (with UART and SWD wire bundles and micro-USB cable).
-   Cables
    -   To tester: USB micro-B from fake to the tester.
    -   To breadboard: micro-B, USB-C, or barrel, for power.
    -   JST-SH cable: to Pi Debug Probe SWD.

## Board choice

Only the versions with headers have a JST-SH SWD connector;
the plain Pico 2 and 2 W have through holes,
which need a three-pin header soldered in:
One firmware runs on either the Pico 2 or the Pico 2 W.

## Breadboard wiring


The board sits as the tester's does:

-   USB connector up and its top pins in row 1,
-   leaving two empty columns on either side.

The power and RGB LED breakouts go below the board on the right,
the single LED on the left.

The power wiring is 5 V, not the tester's 3.3 V.

```text
                         Keyboard & CDC (micro-B)
                                   🡹
                                   🡻
row  1   UART yellow 🡺 GP0 TX                VBUS 🡸 5 V rail
row  2   UART orange 🡺 GP1 RX
row  3   UART black  🡺 GND                    GND 🡺 GND rail
..
row 11                                        RUN    reset button
.                                                            |
row 13                                        GND    reset button
...
row 18   resistor      GND
.
row 20   LED anode (long) GP15                GP16 🡺 RGB In
                                   🡹
                                   🡻
..                            SWD (JST-SH)
row 22                             |      RGB 5 V          🡸 5 V rail
row 23   LED cathode & resistor    |      RGB GND          🡺 GND rail
row 24                             |      RGB In           🡸 GP16
.
row 26                             power breakout GND  🡺 GND rail
...
row 30                             power breakout 5 V  🡸 5 V rail
```


-   Power:
    -   Power breakout below the board:
        -   GND (row 26) to the GND rail
        -   5 V (row 30) to the 5 V rail.
    -   VBUS (right, row 1) from the 5 V rail.
        The VBUS pin feeds the micro-B connector's VBUS,
        so it powers the tester through the fake's USB connector.
    -   GND (right, row 3) to the GND rail.
    -   The probe passes no power, as on the Tiny build.
-   UART0: the probe's bundle on the left:
    -   Yellow (probe RX) on GP0 (TX, row 1)
    -   Orange (probe TX) on GP1 (RX, row 2), can be left off
    -   Black on GND (row 3).
-   Reset: a button from RUN (right, row 11) to GND (right, row 13).
-   LED: on the left, the anode (long lead) in GP15 (row 20)
    and the cathode in row 23,
    with the resistor from GND (row 18) to row 23.
-   Status LED: the breakout on the right at rows 22 to 24,
    -   5 V (row 22) from the 5 V rail,
    -   GND (row 23) to the GND rail,
    -   In (row 24) from GP16 (right, row 20).
-   SWD: the probe's JST-SH cable into the debug connector
    at the board's lower edge.

When powered through VBUS,
don't plug the fake's USB into the real computer.

## LED and sensor shield

Slide the heat shrink over the LED and the tester's light sensor,
so the LED and sensor face each other with a small gap.
Optionally shrink it to hold them in line.
The tube keeps room light out of the sensor,
which would otherwise shift its baseline brightness.

Set the brightness with the resistor
so the tester sees about what it sees from a screen.
A tube holding the LED close to the sensor can overdrive it,
and a saturated phototransistor turns off more slowly,
which would slow the measured brightness drop.
Compare the tester's brightness readings on the fake
with its readings on a real display.

(status-led)=
## Status LED breakout

Neither Pico 2 has an RGB LED.
But the Adafruit [breadboard-friendly NeoPixel][Adafruit NeoPixel]
is a breakout board with a 5050 RGB LED.
The left side has: 5 V, GND, and In.
If you put headers on only that side,
it can sit fully on the right side of the breadboard.

Its supply is 3.5 V to 5 V, so it runs from the 5 V rail.
At 5 V, its data input expects about 3.5 V for a high,
a little above the RP2350's 3.3 V.
That usually works with a short data wire.
If the colors come out wrong,
a diode in series with its 5 V pin drops the supply to about 4.3 V,
which brings the threshold under 3.3 V.

## Shops

-   Board:
    [Pico 2 with headers][Raspberry Pi Pico 2],
    [Pico 2 W with headers][Raspberry Pi Pico 2 W].
-   Status LED: [Adafruit breadboard-friendly NeoPixel][Adafruit NeoPixel].

[Tester Pico 2]: https://typing-latency.readthedocs.io/en/latest/02_build/microcontrollers/pico_2.html
[Raspberry Pi Pico 2]: https://www.raspberrypi.com/products/raspberry-pi-pico-2/
[Raspberry Pi Pico 2 W]: https://www.raspberrypi.com/products/raspberry-pi-pico-2-w/
[Adafruit NeoPixel]: https://www.adafruit.com/product/1312
