# Introduction

The fake computer was created to confirm
the accuracy of the latency tester's results.
A microcontroller with LED and predictable timing
creates known latency profiles for the tester to measure.
The tester's latency outputs can then be compared
against the fake's configuration and log,
on a real computer.

The fake retrieves two streams of data from the tester:

-   HID data to change the LED brightness.
-   CDC data to forward to the real computer as is.

## How the fake is used

The fake helps to:

-   Check the accuracy of the tester's final latency results.
-   Measure the delay in the tester's brightness sensing circuit.

Agreement ± 2 milliseconds between what would be expected from
the fake's settings and what the tester reports is close enough,
for the current tester and the initial fake.
The tester only reports brightness every millisecond,
and does that based on measurements in only the first half
of the millisecond.
This can be checked in the aggregate summary statistics, or,
as a refinement, from a log of the delay the fake created for each
transition.

The time for an onboard LED brightness to ramp up or down is very brief.
So any measured slowness to the brightness increase or decrease,
once a change starts, is from the sensing circuit.

## Input flows and actions

The response to polled keyboard input is simple,
the `#` and backspace keys toggle the LED on and off.
For the details, see [Keyboard processing](hid.md).
CDC input processing is even simpler,
it gets forwarded to the real computer and need not be examined.
For the details, see [CDC forwarding](cdc.md).

The pattern of the inputs and the actions the fake takes is:

-   CDC → forward
-   Repetitions of a latency test consisting of:
    -   CDC → forward
    -   Repetitions of typing and backspacing consisting of:
        -   HID `#` down → schedule LED to `CHAR`
        -   Possible CDC → forward
        -   HID `backspace` down → schedule LED to `BLANK`
    -   CDC → forward

The fake ignores other HID input, including the key up events.

The CDC data and the HID '#' or backspace may occur in other
orders, but the actions are always as above.

## What differs from a real computer

The fake removes everything between the USB port and the pixels:
no operating system, editor, graphics card, or display panel.
In their place are a fixed processing delay and a fixed refresh cadence,
both compile-time constants,
so the time from the fake receiving the key to the LED changing
is known in advance, by default 6 ms to 16 ms.

The typed report doesn't show on the fake's LED display,
but the results reach the real computer over the CDC-to-UART forwarding.

The fake uses the USB HID boot protocol
to communicate with the keyboard (the tester)
while most real keyboards and computers
would use the more flexible report protocol.
The tester starts in the report protocol
before being switched to the boot protocol by the fake.
In most cases, the bytes sent under either protocol are the same;
the boot protocol is a simpler fixed way of defining those bytes.

## System details

Status tracking:
Tracking of the fake's status is done on the
real computer with SWD messages sent by the fake
on fake boot and tester CDC and HID connect;
the LED isn't used for displaying the fake's status.
Real computer tracking of the progress of latency tests themselves
is done using the graph utility's console UI and the graph outputs,
from listening to the forwarded CDC data.

Reconnect:
When the tester detaches from the fake, the LED returns to BLANK.
On attach of the tester, the fake re-enumerates and reopens both
the HID and the CDC.

SWD connection:
The fake is flashed over SWD with the Pi Debug Probe
and uses SWD for status and debug output.

The fake is built with an RP2040 and a Pi Debug Probe.

Microcontroller:
A Pimoroni Tiny 2040 is used as it has through-hole pins for the SWD
and the Tiny 2350 doesn't expose the SWD pins.


