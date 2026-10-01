# Building the breadboard

The parts and wiring for the fake provide:

-   USB keypresses and CDC results in
-   LED out for the tester to watch
-   UART results out to the Pi Debug Probe
-   SWD header for logging and flashing
-   Power in

## Parts

-   Microcontrollers:
    -   Pimoroni Tiny 2040: the fake, with header strips.
    -   Raspberry Pi Debug Probe: for UART and flashing
        (with UART and SWD wire bundles and micro-USB cable).
-   Header strip: three-pin (plus solder and soldering iron).
-   Breadboard: quarter size.
-   Power connector breakout: to power the fake and the tester.
-   Cable to breadboard: micro-B, USB-C, or barrel, for power.
-   Cable to tester: USB C-to-C, from fake:host to tester:device.
-   LED: 3 mm or 5 mm through-hole, diffused, single color.
    A colored LED rather than white avoids the phosphor's brief afterglow.
    Pick a color the tester's HW5P-1 sensor responds to well.
-   Resistor: in series with the LED, to set its brightness.
    Start at a few kΩ rather than the usual ~220 Ω.
-   Heat shrink tube: black, to fit over the LED and the sensor together.

## Breadboard wiring

Tiny 2040 inserted with the first row empty (by the USB connector)
for easy unplugging of the USB cable.

```text
          Keyboard & CDC
                🡹
                🡻
Power 🡺   5 V  USB   TX   🡺 UART (CDC) yellow Pi Debug Probe jumper
          GND      (RX)
          -           -
          -           -
          -           -
          -           -
          -           -
          GND  SWD  GP7   🡺 LED longer anode lead
                🡹
                🡻
         Flash and print
```

-   Power: connector on the breadboard, as the probe passes no power.
    -   5 V:
        -   For the fake and tester to regulate to their own 3.3 V.
            The probe uses its own USB cable to regulate to its own 3.3 V.
        -   The 5 V pin shares the VBUS node with the USB-C connector,
            so it feeds the tester's power through the fake's USB connector.
    -   GND:
        -   The supply return.
    -   Connector: barrel, USB-C, or micro-B.
    -   Wiring: left side 5 V (VBUS) and adjacent GND from the connector pins.
-   UART0: jumper bundle from the Pi Debug Probe.
    -   Left: GND sharing the row with the power return.
    -   Right: GP0 (TX) to probe RX, GP1 (RX) to probe TX,
        though only TX, fake to computer, carries data.
-   SWD: three-pin header soldered into the SWD through holes,
    for the probe's cable bundle, including GND.
-   LED: GP7, on the right, to the LED's anode (long lead).
    The cathode (short lead) goes to a free row on the right,
    and the resistor comes over from GND on the left to that row.
-   Reset: on board to reset the LED state after a test if needed.

When powered through the 5 V pin,
don't plug the fake's USB into the real computer.

## LED and sensor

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
