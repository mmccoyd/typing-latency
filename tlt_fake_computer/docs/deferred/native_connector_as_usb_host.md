# Using native-connector as USB:host

This describes use of the fake's hardware USB to link to the tester
for more assured USB fidelity and the issues that use raises in practice.
The added PIO-driven USB connector links to the real computer.
Status: Deferred pending PIO-connector as USB:host polling-jitter results.

An option is to create the to-tester and to-real-computer links as:

-   `PIO-connector`: to real computer (as USB:device)
-   `native-connector`: to tester (as USB:host), for assured fidelity.

The fake needs a high-quality fake-to-tester link to do its job,
but a PIO-connector as USB:host likely creates a high-quality link as well.

## Power when PIO-connector links to real computer

The Pimoroni Tiny 2350 board can be powered through its 5 volt `VBUS` pin,
which feeds the same power node as the native-connector's `VBUS`.

The native-connector can then provide 5 volts out to the tester,
as long as nothing is feeding power back in through
the native-connector at the same time.

The fake gets its own power through its `VBUS` and `GND` pins
wired to a PIO-connector on the breadboard.
That PIO-connector draws bus power from the real computer as usual.
The two data pins for PIO come through the PIO-connector as well.

## Issues with flashing native-connector as USB:host

Flashing is what complicates this in practice,
making it not the first plan to go with.

Flashing must be done on the native-connector.
But once flashed that's the USB:host.
So for every flash, the user must:

-   Remove two connections and add one, to flash
-   Remove one and add two, to run.

