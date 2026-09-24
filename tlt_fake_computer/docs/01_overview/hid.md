# Keyboard processing

Creating an accurate keypress to LED timing is the fake's core job.

The keyboard to LED pipeline has three build parameters:

-   LED update interval: 2 ms to 20 ms (500 Hz to 50 Hz), in microseconds.
-   Processing delay: 1 ms to LED update interval, in microseconds.
-   Dark or light background: Whether `#` turns the LED on or off.

By default, they're:

```
LED_REFRESH_US = 10'000
HID_INPUT_DELAY_US = 6'000
LED_BACKGROUND_DARK = true
```

The microcontroller 64-bit microsecond clock zero time is the start of
the display refresh interval cadence.

The USB HID is Full-Speed USB 1.1 with 1 ms (1,000 Hz) polling.
1 ms polling is the norm for good keyboards.
The faster High-Speed USB isn't used as it's rare
and needs faster hardware for the fake.

With those interval and delay limits,
any new HID input belongs in either the next LED update
or the one after,
so the processing and display pipeline can be a two element queue.

HID input is timestamped at transfer completion,
a shared event that the tester records as HID acknowledgment.

The core HID processing is:

-   If `#` or backspace was pressed,
    the last of them in the HID message is found. Then:
    -   If the transfer-complete plus the delay occurs
        before the next LED update,
        that key replaces `queue[0]` and the later `queue[1]`.
    -   Otherwise, it replaces just the later `queue[1]`.
-   At each LED update interrupt:
    -   The LED pins are set from `queue[0]`
    -   Then the later `queue[1]` is copied into `queue[0]`.

Tester patterns:
The fake is only designed for the `hash1` and `backspace1` patterns,
which are covered by the above `#` and backspace rules.

USB HID protocol:
The fake uses the HID boot keyboard protocol
as it's simple and is supported and advertised by the tester.

## LED mode: dark or light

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

A compile argument sets the mode.

## No PWM LED brightness

To skip issues of pulse width modulated brightness levels
and brightness sampling,
the LED's separate red, green, and blue levels are set fully on or off each.
