# Notes about using native USB for the host port

This complicates flashing a little but can be done.

The Pimoroni Tiny 2350 can be powered by its 5 volt `VBUS` pin,
as long as the hardware USB connector is used for power out only.
So the USB host can be an extra USB connector wired to
`VBUS`, `GND`, and two PIO pins.

