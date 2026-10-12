# HID to LED reference

These are reference details for the HID-to-LED path.

## Why only two pending LED tick plans

With the configured delay bounded by the refresh interval,
any new HID input belongs in either the next LED refresh tick
or the one after that.

## HID keypresses

### Only two keycodes change the LED

The fake responds to two IDs
from the [HID Keyboard/Keypad Page (`0x07`)](https://usb.org/hid)
with specific shift key states.

-   `0x20`: "Keyboard 3 and `#`" when either the left shift `0xE1`
    or right shift `0xE5` is pressed.
-   `0x2A`: Backspace when neither shift is pressed.

Excluding backspace with shift means that
`CHAR` and `BLANK` can never both appear in the same
HID keyboard report.

The Non-US `#`, `0x32`, is ignored, as are all other keycodes.

A report with `ErrorRollOver` is ignored,
but memory of prior held keys is cleared.

### Press detection versus continuing key

The fake responds to new presses of `#` or backspace (as defined above),
so the presence of either in the prior report is remembered.
A report identical to the prior one is ignored.

A reported `3` that gains a shift in the next report
is a new press of `#`.

### Late press processing

Any press that's somehow processed too late to add
to its appropriate tick is dropped and logged as a `late_press` message,
without changing the LED.
This should only occur from an implementation bug,
as overloading by the tester is unlikely at 1 kHz polling.

## HID connection

### The boot protocol is used

The fake uses the HID boot keyboard protocol,
because it's simple and is supported and advertised by the tester.

### Polling rate is 1 kHz

The USB host HID is Full-Speed USB 1.1 with 1 ms (1,000 Hz) polling.

1 ms polling is the norm for good keyboards.
The faster High-Speed USB isn't used as it's rare
and needs faster hardware for the fake.

### Idle rate

The fake sets the idle rate to 0,
so the tester sends a report only when its report changes.

The fake accepts a stall on this request, as the HID spec allows,
and a tester that keeps a nonzero idle rate only repeats unchanged
reports, which the fake ignores.

### Connection lifecycle

After each USB attach, the fake opens the tester's HID interface:
it sets the boot protocol and the idle rate, then starts polling.
The timer below runs only while the tester is attached.

-   Attach:
    -   Starts the [`HID_CONNECT_TIMEOUT`](build_parameters.md) timer.
-   Open attempt:
    -   If the interface accepts the boot protocol:
        -   Stops the timer.
        -   Clears red from the status LED.
        -   Logs a `hid_connect` message.
    -   Otherwise, if the boot-protocol request stalls:
        -   Stops the timer.
        -   Sets the status LED to red.
        -   Logs a `hid_refused` message.
-   Timeout, if the timer expires before open:
    -   Sets the status LED to red.
    -   Logs a `hid_none` message.
-   Detach:
    -   Stops the timer.
    -   Clears red from the status LED.
    -   Logs a `hid_loss` message, if the interface had opened.
    -   For the effect on the LED, see the [System reference](system.md).

Waiting with nothing attached isn't an error,
and the tester's own attach, detach, and reattach at boot
restart the timer rather than setting red.

## LED brightness

### LED background: dark or light

To allow testing with increasing or decreasing brightness,
the fake can have a dark or light background to its LED.

The fake's job is to manage what's under the tester's sensor, the LED.
On a real computer, under the sensor is a bit of screen text.
For simplicity the fake simulates only whether that bit of text
is empty `BLANK` (a space character)
or has something `CHAR` (a `#` character).

`BLANK` is the normal "no character has been typed" state.
`CHAR` is the "a character has been typed" state.
For each background, there is a `BLANK` and a `CHAR` brightness.

Dark background has:

-   `BLANK` = LED off
-   `CHAR` = LED on

Light background has:

-   `BLANK` = LED on
-   `CHAR` = LED off

### LED: full on or full off

To skip issues of pulse-width-modulated brightness levels
and brightness sampling,
the LED brightness is set fully on or off.
Its max brightness is set in the breadboard wiring, not in the firmware.
