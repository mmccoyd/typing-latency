# Operation

<!-- vale Google.Ordinal = NO -->

The fake computer responds to typing from the tester
just like a normal computer would,
but it passes the tester's CDC data through to the real computer.

This steps through the fake's interaction.

The [spec](../index.md) says what the fake does;
this page traces measurement of one keypress through it.
Status: ahead of the built-out fake.

## Assumptions and simplifications

This walk-through assumes:

-   The tester is plugged into the fake's USB connector.
-   The fake's UART output pins are connected to a
    Pi Debug Probe that's connected to a real computer.
-   The real computer uses the graph utility to graph and log
    what it receives.
-   The tester's light sensor sits over the fake's LED.
-   The fake was built for dark mode,
    so `BLANK` is LED off and `CHAR` is LED on.

It simplifies the test sequence to one keypress of `#`, typed once,
no repetitions.

## Operation sequence

Two phases, colored as in the main user documentation diagram:

-   Type: the tester sends the keypress and the fake processes it,
    in red.
-   Measure: the tester detects the LED change and reports the latency,
    in blue.

Changes from the real computer steps are marked with
change bars in the sequence list.
The step numbers match the user documentation's operation page.
The tester's steps are the same there and here;
the fake's steps take the numbers the computer's steps had.


```{pikchr} 01_overview/fake_overview.pikchr
---
align: center
alt: >-
  The tester, upper left, plugs into the fake computer's host port.
  The fake's LED sits above it, next to the light sensor.
  The fake's UART pins lead down to a real computer
  that logs the forwarded results.
---
```

Type

% Same

1.  You press the Test button on the tester.

2.  The tester records the time on its clock
    and adds a `#` keypress to its outgoing USB queue.

3. USB poll

-   Every 1,000th of a second (every **1 ms**)
    the fake's USB host subsystem
    checks with the keyboard (the tester)
    to learn what keys are held down.
    The cadence is set by the host USB controller clock's frame timer.
-   The tester reports the '#' as down (pressed).
-   The fake acknowledges that it retrieved the keyboard state,
    and **notes the time**.

4.  The tester starts recording brightness from its sensor,
    with time stamps from its clock,
    now that it knows the fake has the keypress.

:::{container} changed

5.  The fake's USB host stack hands the press to the "user space."

6.  Only `#` or backspace presses are reacted to;
    all other keyboard input is ignored.

7.  If the **arrival time plus 6 ms delay** ends before the next LED update,
    change the `led_queue[0]` to reflect the press.
    Otherwise, change `led_queue[1]` to reflect it.

8.  Every 100th of a second (every **10 ms**),
    the pending LED update, if any, gets sent to the LED pins,
    based on the GPU's clock.

9.  The LED changes its brightness, which settles in microseconds.

:::

Measure and report

% Same

10. The change in display brightness changes the voltage of the light sensor circuit.

11. The tester decides the expected brightness change arrived.

12. The tester computes the latency,
    from queuing the keypress to the change arriving.

13. The tester types its report:
    a backspace to remove the `#`, then the report text.

:::{container} changed

14. The fake reacts to one key in that typed report.
    Backspace sets the LED back to `BLANK`.
    The typed report body gets dropped, as beyond the LED's ability.

:::

15. The tester sends its detailed data over its USB serial channel.

:::{container} changed

16. The fake forwards those bytes from its host port to its UART port,
    and acknowledges them to the tester only after forwarding,
    so it never builds a backlog.

    On **the real computer**, a serial logger or the graph utility
    **receives the detailed report data**, as it would from the tester directly,
    and displays and logs it so you can check whether the tester reported
    the fake's latency accurately.

:::

## What was simplified

-   Key release and longer sequences:
    The fake ignores releases and reacts only to `#` and backspace presses.
-   Repetitions:
    the tester measures many repetitions and sends one final report.
    The fake sees a `#` and a backspace per repetition, then the report.
-   Light mode:
    the built-in `BLANK` and `CHAR` colors swap,
    so the tester measures a brightness drop.
    The steps don't change.
-   Too little brightness change:
    when the change is too small to trust,
    the tester types a report that starts
    "Not enough brightness separation,"
    and sends no final data over serial.
-   Polling pauses:
    the fake may stop polling its USB port during the waits in steps 7 and 8.
    Serial data is delayed, not dropped.

## What differs from a real computer

The fake removes everything between the USB port and the pixels:
no operating system, editor, graphics card, or display panel.
In their place are a fixed processing delay and a fixed refresh cadence,
both compile-time constants,
so the time from the fake receiving the key to the LED changing
is known in advance, 6 ms to 16 ms.
Whatever the tester measures beyond that and the USB polling wait
is the tester's own sensing and deciding.

The typed report doesn't show on the fake's LED display.
The results reach the real computer only over the CDC-to-UART forwarding.
