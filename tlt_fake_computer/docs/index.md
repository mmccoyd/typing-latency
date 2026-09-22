# Fake computer

To measure the tester's accuracy,
this code creates a microcontroller "computer" with
known input latency from USB keyboard input to LED brightness change.
Typing '#' or backspace toggles the LED on or off.
The fake forwards the tester's latency results to a real computer.
Status: Just started, with refreshed spec, and outdated C++ skeleton firmware.

This microcontroller-based "computer" allows checking for
delays in the brightness sensing circuit
and confirming the final latency results.
The time for an onboard LED brightness to ramp up or down is very brief.
So any measured slowness to the brightness increase or decrease,
once a change starts, is from the sensing circuit.

Built with an RP2040 and a Pi Debug Probe, it has two functions:

-   Keyboard input of `#` or backspace toggles the LED on or off
    based on a configured processing delay and LED update frequency.
-   CDC data from the tester is passed through to a real computer
    over UART using a Pi Debug Probe.

## How the results are used

The tester's latency and brightness graphs for the fake
are compared to the fake's delay and interval configuration
as a manual check to see:

-   How long it takes the light sensor to respond to what should be
    a virtually instant ramp between on/off LED states.
-   If the reported latency range matches the delay and interval parameters
    used for the fake.
    In aggregate, sub millisecond agreement is all that is needed
    as a first check.
    Particularly as the tester only measures in half of each millisecond
    and attributes its mean to the beginning of the millisecond.
    Finer measurement would be nice,
    but the tester needs to tighten its measurements for that to be meaningful.

## Details

Reconnect:
When the tester detaches from the fake, the LED returns to BLANK.
On attach of the tester, the fake re-enumerates and reopens both
the HID and the CDC.

Tester patterns:
The fake only works for the `hash1` and `backspace1` patterns,
as the fake simplifies to handling only the `#` and backspace keys.

USB HID protocol:
The tester uses
the standard 8-byte boot keyboard report layout:
1 byte of modifier flags, one reserved byte, and 6 key ID bytes.

SWD connection:
The fake is flashed over SWD with the Pi Debug Probe
and uses SWD for status and debug output.

Microcontroller:
A Pimoroni Tiny 2040 is used as it has through-hole pins for the SWD
and the Tiny 2350 doesn't expose the SWD pins.

```{toctree}
:maxdepth: 2

01_overview/index
03_build/index
05_internals/index
07_development/index
```
