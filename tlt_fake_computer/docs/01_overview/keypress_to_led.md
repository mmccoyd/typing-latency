# Keypress to LED

An accurate keypress to LED timing simulation is the fake's core job.

The keyboard to LED pipeline has three build parameters:

-   LED update interval: 20 ms to 2 ms (50 Hz to 500 Hz), in microseconds.
-   Processing delay: 1 ms to LED update interval, in microseconds.
-   Dark or light background: Whether `#` turns the LED on or off.

With those limits,
the processing and display pipeline is a two element queue.
HID input is timestamped when it's acknowledged.
If the delay ends before the next update,
a press of `#` or backspace replaces `queue[0]`,
otherwise it replaces `queue[1]`.
Other HID inputs are ignored.
At each LED update interrupt, the LED pins are set from `queue[0]`
and `queue[1]` is copied into `queue[0]`.

The USB HID connection is Full-Speed USB with 1 ms polling.

The LED for the simulation is used only for the typing simulation,
not also for other system status.


## Keyboard HID input changes LED brightness

In handling its input from the keyboard,
the fake simulates both a delay in processing and a refresh-rate cadence
for the LED (display).
Both are set at compile time.

By default, they're:

```
PROCESS_DELAY = 6 ms
REFRESH_HZ = 100 Hz
```

The microcontroller clock zero time is the start of
the display refresh interval cadence.
When the fake gets a HID input from the keyboard,
it notes the time and decides what it needs to do to the LED.
With the above defaults, the delay could range from 6 ms to 16 ms.
The delay isn't half the refresh interval on purpose:
the minimum of that range then identifies the processing delay on its own,
and the rest is refresh alignment.

When the input requires a delay before changing the LED,
the fake can pause the HID and CDC polling
until it finishes its processing and refresh interval wait times.
That isn't good fidelity, but is sufficient for a basic fake.

## LED mode: dark or light

To allow testing with increasing or decreasing brightness,
the fake has a dark mode and a light mode.

The fake's job is to manage what's under the tester's sensor, the LED.
On a real computer, under the sensor is a bit of screen text.
For simplicity all we care about is if that bit of text
is empty `BLANK` (a space character) or has something `CHAR` (a `#` character).

`BLANK` is the normal "no character has been typed" state.
`CHAR` is the "a character has been typed" state.
For each, there is a `BLANK` and a `CHAR` color.

Dark mode has:

-   `BLANK` = LED off
-   `CHAR` = LED on white

Light mode has:

-   `BLANK` = LED on white
-   `CHAR` = LED off

A compile argument sets the mode.

## No PWM LED brightness

To skip issues of pulse width modulated brightness levels,
the LED colors are set full on or off each.

