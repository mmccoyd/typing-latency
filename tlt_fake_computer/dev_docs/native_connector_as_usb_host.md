# Using native-connector as USB:host

This describes use of the fake's hardware USB to link to the tester
for more assured USB fidelity and the issues that use raises in practice.
The link to the real computer then moves to either
an added PIO-driven USB connector or a plain UART.
Status: The UART variant is the plan as of 2026-09-20;
the PIO-connector-as-device variant stays here as the alternative.

An option is to create the to-tester and to-real-computer links as:

-   `PIO-connector`: to real computer (as USB:device)
-   `native-connector`: to tester (as USB:host), for assured fidelity.

The fake needs a high-quality fake-to-tester link to do its job,
but a PIO-connector as USB:host likely creates a high-quality link as well.

## Power when PIO-connector links to real computer

The Pimoroni Tiny 2040 and 2350 boards
can be powered through their 5 volt `VBUS` pin,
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

A debug probe on the SWD pins removes the swap:
flashing goes over SWD, the native-connector stays wired to the tester,
and nothing is plugged or unplugged between builds.
That's the usual flashing route for Rust toolchains,
so it costs little there.

## UART out instead of a PIO device port

This is the planned layout.
The device port had one job:
carry the tester's serial bytes to the real computer.
A UART does that job too.
The fake forwards the bytes it receives on its host port out a UART pin,
and a USB-to-UART adapter on the breadboard carries them to the real computer.

The native-connector is the USB:host, as above,
and there's no second USB stack at all.
That drops the PIO USB code, the timing it needs,
and the clock-jitter question this deferral is waiting on.
It matters most where the toolchain has no mature PIO USB host,
as with the Rust crates,
while the hardware host controller has a well-trodden driver.

The real computer doesn't notice the change.
The graph utility lists every serial port the OS has
and opens whichever path you give it,
and `tio` does the same,
so the adapter's port works exactly as the tester's own port does.

What does change:

-   Baud is real.
    A USB CDC port ignores the baud setting,
    but a UART runs at it.
    The fake's UART has to match what the listener opens,
    and the graph utility opens at 115200.
-   Forwarding is slower.
    A 30-transition run is about 50 KB of serial data,
    roughly 1.6 KB per `ab` document,
    which is about 140 ms per transition at 115200 baud.
    The fake acknowledges the tester's CDC data only after forwarding,
    so the tester sees that delay on each acknowledgment.
    The spec allows delayed acknowledgment,
    but a faster UART rate would need a matching baud option
    on the graph utility.
-   One more part.
    A USB-to-UART adapter and three wires replace the PIO-connector
    and its two resistors.

