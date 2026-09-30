# Example operation to analysis

<!-- vale Google.Ordinal = NO -->

This is an example walk through of how
the tester, the fake, the debug probe, and the real computer
interact and how that provides the data needed for analysis.
For ease of reading, it uses perfect clocks:
HID polls happen on the millisecond,
the LED refresh happens on every multiple of 10 milliseconds.

## Operation sequence

This mirrors the layout of the user documentation's
operation page.
Like that page, it simplifies the sequence to one keypress of `#`.
It expands on some original steps to give context for what the fake does,
and fake steps replace many of the original computer's.
Changes from the real computer steps are marked with
change bars in the sequence list.

It assumes:

-   The tester is plugged into the fake's USB connector with
    the light sensor over the LED.
-   The fake's UART output pins are connected to a
    Pi Debug Probe that's connected to a real computer.
-   The real computer uses the graph utility to graph and log
    the CDC traffic, and logs the SWD traffic.
-   The LED refresh interval is 10 ms, and the processing delay is 6 ms.

```{pikchr} 01_overview/fake_overview.pikchr
---
align: center
alt: >-
  The tester, upper left, plugs into the fake computer's host port.
  The fake's LED sits above the fake, next to the light sensor.
  Inside the fake, keypresses pass up through a fixed delay
  to a 10 ms LED update.
  Below, a Pi Debug Probe carries two streams to a real computer:
  the tester's CDC results, forwarded over UART,
  and the fake's own SWD log of when each press arrived
  and the latency it created.
  The real computer shows both logs side by side,
  linked by the test's start time.
---
```

Type

% Same

1.  You press the Test button on the tester.

    ```{eval-rst}
    a.  The tester sends a CDC ``pre_start`` message,
        with a timestamp from the tester's clock.

    .. container:: changed

        b.  The fake logs the tester's timestamp
            with a timestamp from the fake's clock.
            The CDC message itself is passed
            to the real computer, as all CDC messages are.
    ```

2.  The tester gets another timestamp from its clock
    and adds a `#` keypress to its outgoing USB queue.

3.  The keyboard is polled every 1,000th of a second (every **1 ms**)
    for keypress state:

    ```{eval-rst}
    a.  The fake's USB host checks with the keyboard (the tester)
        to learn what keys are held down.
    b.  The tester's USB device reports that ``#`` is down (pressed).
    c.  The fake's USB host acknowledges that it retrieved the keyboard state.

    .. container:: changed

        d.  The fake saves the arrival time.

    e.  The tester saves the acknowledgment time.
    ```

4.  The tester starts recording brightness from its sensor,
    with time stamps from its clock,
    now that it knows the fake has the keypress.

:::{container} changed

5.  The fake's USB host stack hands the HID report
    to the fake's keyboard handler.

6.  Only `#` or backspace presses are reacted to;
    all other keyboard input is ignored.

7.  If the **arrival time plus 6 ms delay** ends
    before or at the next LED update,
    the LED change is scheduled for the coming LED update.
    Otherwise, the change is scheduled for the LED update after that.

8.  Every 100th of a second (every **10 ms**),
    the pending LED update, if any, gets sent to the LED pin,
    based on the fake's clock.
    The arrival time and latency of the press are logged to SWD.

9.  The LED changes its brightness,
    settling in a few microseconds on the breadboard.

:::

Measure and report

% Same

10. The change in display brightness
    changes the voltage of the light sensor circuit.

11. The tester decides the expected brightness change arrived.

12. The user latency is determined and reported.

    ```{eval-rst}
    a.  The tester calculates the user latency
        from the queuing of the keypress to the change arriving.
        It sends that latency over CDC.

    .. container:: changed

        b.  The fake forwards the user latency
            to the real computer.
    ```

13. The tester types its report.

:::{container} changed

14. The typed report doesn't change the LED as it has neither `#` nor
    backspace.
:::

15. The tester sends its detailed report over CDC.

:::{container} changed

16. The real computer gets the detailed report.

    ```{eval-rst}
    a.  The fake forwards the CDC report from its host port to its UART port.
    b.  On **the real computer**, a serial logger or the graph utility
        **receives the tester's detailed report data**,
        as it would from the tester directly.
        It displays and logs it so it can be checked against
        the fake's report of the created latency.
    ```

17. The observed versus created latencies
    can be compared on the real computer
    by using the `pre_start` times to
    align the CDC and SWD logs.

:::

### What was simplified

-   Repetitions:
    the tester measures many repetitions and sends one final report.
    The fake sees a `#` and a backspace per repetition, then the report.
-   Light mode:
    the built-in `BLANK` and `CHAR` colors swap,
    so the tester measures a brightness drop.
    The steps don't change.

## Creating data for analysis

The fake's SWD logs allow comparing the created latency of the
fake with the user latency the tester reports,
through the tester's observed latency that can be derived from the CDC log.
Once the tester, fake, debug probe and real computer are connected,
and some tests logged,
those logs allow some accuracy checks.

### Splitting the logs

Splitting the SWD log file into manageable per-test chunks is the first step,
and is simplified by the lines logging each test's `pre_start` time.

```text
event=pre_start tester_us=200000 fake_us=300000
```

### Comparing transition latency

For one ab transition,
the check is between
the fake's log of the created latency (in the SWD log)
and the tester's observed latency (derived from the test's `.json` file).
The created latency log shows when the fake got the input
and the delay until it changed the voltage going to the LED.
This is the span of events the fake can accurately see and control.

```text
event=press key=hash arrival_us=339000 latency_us=11000
```

The latency tester
measures the ab transition
user latency from when the tester queued the keypress for
USB output until when the tester saw the brightness
cross the B goal line.
But the closer comparison is with the tester's observed latency,
which can be derived from the `ab` transition JSON.
Though it inherits a reported-by-millisecond imprecision
from the user latency.

```json
{
    "type": "ab",
    "hid_press_que_timestamp_us": 238400,
    "hid_press_ack_from_press_us": 600,
    "latency_ms": 12
}
```

```text
observed latency = latency_ms x 1,000 - hid_press_ack_from_press_us
                 = 12 * 1,000 - 600
                 = 11,400
```


So if tester and fake both measure perfectly and timestamp instantly:
the observed latency is within a millisecond of the created latency.

```text
observed latency is roughly created latency
```

In the above example,
the pre_start message says the test started at tester time
200,000 and fake time 300,000.
So the JSON `ab` message with press queue at 238,400
occurred 38,400 us after the test start.
And it got its `ack` 39,000 us after the test start.

The SWD line, `event=press`, above
is the fake's matching created latency line,
with an arrival time 39,000 us after the test start,
on the fake's clock.
The fake produced 11,000 us of created latency.

From the CDC JSON, the conversion from tester user latency milliseconds
to tester observed latency microseconds gives 11,400.
Which is within the millisecond we expect from the created latency.

### Analysis context

The fake's job is to provide the data to test if this formula holds
for real latency tests,
at least at the millisecond scale.

Checking the progress of the latency tests themselves
is done on the real computer
using the graph utility's console UI and its graph outputs,
from listening to the forwarded CDC data.
