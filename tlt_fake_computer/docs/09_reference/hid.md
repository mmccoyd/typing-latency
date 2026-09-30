# HID to LED reference

These are reference details for the HID to LED path.

## Why only two pending LED tick plans

With the configured delay bounded by the refresh interval,
any new HID input belongs in either the next LED refresh tick
or the one after that.

## HID key presses

### Only two keycodes change the LED

The fake responds to two IDs
from the [HID Keyboard/Keypad Page (`0x07`)](https://usb.org/hid)
with specific shift key states.

-   `0x20`: "Keyboard 3 and `#`" when the left shift `0xE1`
    and/or right shift `0xE5` is pressed.
-   `0x2A`: Backspace when neither shift is pressed.

Excluding backspace with shift means that
`CHAR` and `BLANK` can never both appear in the same
HID keyboard report.

The Non-US `#`, `0x32`, is ignored; as are all other keycodes.

A report with `ErrorRollOver` is ignored,
but memory of prior held keys is cleared.

### Press detection versus continuing key

The fake responds to new presses of `#` or backspace (as defined above),
so the presence of either in the prior report is remembered.
A report identical to the previous one is ignored.

A reported `3` that gains a shift in the next report
is a new press of `#`.

### Late press processing

Any press that's somehow processed too late to add
to its appropriate tick is dropped and logged,
without changing the LED.
This should only occur from an implementation bug,
as overloading by the tester is unlikely at 1 kHz polling.

## HID connection

### The boot protocol is used

The fake uses the HID boot keyboard protocol.
Because it's simple and is supported and advertised by the tester.

### Polling rate is 1 kHz

The USB host HID is Full-Speed USB 1.1 with 1 ms (1,000 Hz) polling.

1 ms polling is the norm for good keyboards.
The faster High-Speed USB isn't used as it's rare
and needs faster hardware for the fake.

### Idle rate

The fake sets the idle rate to 0,
so the tester sends a report only when its keys change.

### Connection lifecycle

After each USB attach, the fake opens the tester's HID interface:
it sets the boot protocol and the idle rate, then starts polling.

-   If the HID interface doesn't open within
    [`HID_CONNECT_TIMEOUT_MS`](build_parameters.md)
    of an attach
    and accept the boot protocol and idle rates,
    the fake sets the on-board LED to red
    and logs `event=error message="No HID connection"`.
-   A detach clears the wait timer, and the next attach starts it again,
    so the tester's own attach, detach, reattach at boot
    doesn't set red.
    -   Red clears when the HID interface opens.
    -   With nothing attached, the fake just waits; that isn't an error.
-   A detach affects the LED changes,
    see the [System reference](system.md).

## LED brightness

### LED mode: dark or light

To allow testing with increasing or decreasing brightness,
the fake has a dark mode and a light mode.

The fake's job is to manage what's under the tester's sensor, the LED.
On a real computer, under the sensor is a bit of screen text.
For simplicity all the fake simulates is if that bit of text
is empty `BLANK` (a space character)
or has something `CHAR` (a `#` character).

`BLANK` is the normal "no character has been typed" state.
`CHAR` is the "a character has been typed" state.
For each, there is a `BLANK` and a `CHAR` brightness.

Dark mode has:

-   `BLANK` = LED off
-   `CHAR` = LED on

Light mode has:

-   `BLANK` = LED on
-   `CHAR` = LED off

### No PWM brightness

To skip issues of pulse width modulated brightness levels
and brightness sampling,
the LED is set fully on or off.
Its max brightness is set in the breadboard wiring, not in the firmware.
