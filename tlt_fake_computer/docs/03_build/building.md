# Building

The parts and wiring for the fake provide: power in to the fake,
UART out to the Pi Debug Probe, and the SWD header for flashing.

## Parts

-   Microcontrollers:
    -   Pimoroni Tiny 2040: Fake, with header strips.
    -   Raspberry Pi Debug Probe: for UART and flashing
        (with UART and SWD wire bundles and micro-USB cable).
-   Header strip: three pin (plus solder and soldering iron).
-   Breadboard: quarter size.
-   Power connector breakout: to power the fake and the tester.
-   Cable to breadboard: micro-B, USB-C, or barrel, for power.
-   Cable to tester: USB C-to-C, from fake:host to tester:device.

## Breadboard wiring

Tiny 2040 inserted with the first row empty (by the USB connector)
for easy unplugging of the USB cable.

-   Power: connector on the breadboard, as the probe passes no power.
    -   5 V:
        -   For the fake and tester to regulate to their own 3.3 V.
            The probe uses its own USB cable to regulate to its own 3.3 V.
        -   The 5 V pin shares the VBUS node with the USB-C connector,
            so feeds the tester's power through the fake's USB connector.
    -   GND:
        -   The supply return.
    -   Connector: barrel, USB-C, or micro-B.
    -   Wiring: left side 5 V (VBUS) and adjacent GND from the connector pins.
-   UART0: jumper bundle from the Pi Debug Probe.
    -   Left: GND sharing the row with the power return.
    -   Right: GP0 (TX) to probe RX, GP1 (RX) to probe TX,
        though only the TX fake-to-computer carries data.
-   SWD: three pin header soldered into the SWD through holes,
    for the probe's cable bundle, including GND.
-   Reset: on board to reset the LED state after a test if needed.

When powered through the 5 V pin,
don't plug the fake's USB into the real computer.

## Flashing

Flashing is from the Pi Debug Probe over SWD.

