# Fake computer

To measure the tester's accuracy,
this code creates a microcontroller "computer" with
known input latency from USB keyboard input to LED brightness change.
Typing '#' or backspace toggles the LED on or off.
The fake forwards the tester's latency results to a real computer.
Status: It's just started, with only a skeleton firmware built.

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

The fake is flashed over SWD with the Pi Debug Probe
and uses SWD for status and debug output.

A Pimoroni Tiny 2040 is used as it has through-hole pins for the SWD
and more mature host USB support.

```{toctree}
:maxdepth: 2

01_overview/index
03_build/index
05_internals/index
07_development/index
```
