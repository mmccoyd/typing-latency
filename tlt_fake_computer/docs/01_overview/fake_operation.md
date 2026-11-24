# Operation walkthrough

<!-- vale Google.Ordinal = NO -->

This details how the tester's and fake's times relate,
how the fake handles a keypress, and how analysis can work.
For ease of reading, it uses perfect clocks:
the USB start-of-frame (SOF) packets happen on the millisecond,
the frame counter runs from system boot,
and the LED refresh happens on every multiple of 10 milliseconds.
There's also no drift between the fake and tester clocks.

## Time syncing

The fake's output is a log of press-arrival to LED-setting for
comparison to the tester's press-queue to change-seen JSON logs.
This lays out how those times and events relate,
separate from what they look like in the logs.

### Narrowing to the `ab` transition

Three things allow matching a fake press entry
to a tester JSON `ab` document.

Just before each test, the tester sends a
`pre_start` document with its clock time,
which the fake logs along with the fake's clock time.
That creates a rough link between the clocks
that's enough to match an SWD log line to the right JSON file,
as tests take some time and aren't run immediately after each other.
The timestamps aren't at the exact same wall time as
the document takes two or three USB packets to send and has
UART forwarding delay as well.

Within a test, both the SWD and JSON files list
the `ab` transitions in sequence over the 20 or so seconds
of a test run.
For the press of each `ab` transition,
the USB frame ID is logged by the tester and the fake.
Those USB frame IDs wrap every 2.048 seconds,
but the above links and sparsity of presses should allow
matching the logs.

### Matching press to photon times

The event both devices see is the USB start-of-frame (SOF)
and the ack/arrival interrupt that soon follows.
Both stamp in their own interrupt handler,
within roughly 18 µs,
plus a tail if a critical section is running elsewhere.

The fake plans its latency from that timestamp.
Below, it says that the press is ready for the LED at
6,000 from arrival,
which is 6,002 µs from when the tester timestamped the ack.

At the next LED refresh, that change gets set on the LED pin,
for a 10,981 created latency,
or 10,983 from the tester's ack.

An ideal tester and LED would see that and 
report it as the observed latency of 10,983.
The user latency would include the initial wait for the USB polling,
here 600 µs.

As the tester truncates its latency reports to milliseconds,
it would report 11 ms.

```text
Location & event   Tester      Fake     From ack   Note  (times in µs)
----------------   ------      ----     --------   ----------------------
Test pre_start    200,000   300,000            -   Different events in reality

---
Tester ab document:
  Press queued    238,417         -         -600   User latency starts
  Frame ack       239,017         -            0   Ack stamp
  Frame ID            339                      -   SOF, read at ack

---
Hardware:
  SOF             239,000   339,000          -17   SOF each ms
  Frame ID            339       339            -   Fake ms mod 2,048

---
Fake IN handler:
  Frame arrival         -   339,019            2   Arrival stamp
  Frame ID                      339            -   SOF, read at arrival

Fake planning:
  Change "ready"        -   345,019        6,002   Arrival + 6 ms, past 340,000

Fake press log (SWD):
  Arrival               -   339,019            2   Arrival stamp
  LED set               -   350,000       10,983   Tick after next
  Created latency            10,981            -   Arrival → LED set
  Frame ID                      339            -   SOF, linking to ab message

---
Ideal tester and LED:
  Ideal seen      250,000                 10,983   Brightness crosses B goal
  Ideal observed   10,983                      -   Ack → seen
  Ideal user lat.  11,583                      -   Ideal observed + 600

Tester ab document:
  User latency     11  ms                      -   Queued → seen, truncated to ms
```

With the above ideal tester,
the observed latency differs from the created latency
only by 2 µs,
the difference between the USB timestamps
(ack versus arrival).
The reported user latency is within a millisecond of
the ideal user latency.
Which is as close as the millisecond reporting allows.

Determining results on the real tester is what the fake
allows.

## Operation sequence

This is an example walkthrough of how
the tester, the fake, the debug probe, and the real computer
interact and how that provides the data needed for analysis.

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

3.  The tester records brightness from its sensor,
    with timestamps from its clock,
    until it sees the brightness change from the keypress.

4.  The keyboard is polled every 1,000th of a second (every **1 ms**)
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

:::{container} changed

5.  The fake's USB host stack hands the HID report
    to the fake's keyboard handler.

6.  The fake only reacts to `#` or backspace;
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

## Creating data for analysis

The fake's SWD logs allow comparing the created latency of the
fake with the user latency the tester reports,
through the tester's observed latency that can be derived from the CDC log.
Once the tester, fake, debug probe, and real computer are connected,
and some tests logged,
those logs allow some accuracy checks.

### Splitting the logs

Splitting the SWD log file into manageable per-test chunks is the first step,
and is simplified by the lines logging each test's `pre_start` time.

```text
event=test_pre_start tester_us=200000 fake_us=300000
```

### Comparing transition latency

For one `ab` transition,
the check is between
the fake's log of the created latency (in the SWD log)
and the tester's observed latency (derived from the test's `.json` file).
The created latency log shows when the fake got the input
and the delay until it changed the voltage going to the LED.
This is the span of events the fake can accurately see and control.

```text
event=press key=hash arrival_us=339019 frame=339 tick_us=350000 latency_us=10981
```

The latency tester
measures the `ab` transition
user latency from when the tester queued the keypress for
USB output until when the tester saw the brightness
cross the B goal line.
But the closer comparison is with the tester's observed latency,
which can be derived from the `ab` transition JSON,
though the observed latency inherits a reported-by-millisecond imprecision
from the user latency.

```json
{
    "type": "ab",
    "hid_press_que_timestamp_us": 238417,
    "hid_press_ack_from_press_us": 600,
    "hid_press_ack_frame": 339,
    "latency_ms": 11
}
```

```text
lowest observed latency  = latency_ms × 1,000 - hid_press_ack_from_press_us
                         = 11 × 1,000 - 600
                         = 10,400
highest observed latency = 11,399
```

So if tester and fake both measure perfectly and timestamp instantly,
the created latency is within the possible range for the observed latency.

```text
observed latency range include the created latency
```

In the above example,
the `pre_start` message says the test started at tester time
200,000 and fake time 300,000.
So the JSON `ab` message with press queue at 238,417
occurred 38,417 µs after the test start.
And it got its ack 39,017 µs after the test start.

The SWD line, `event=press`, above
is the fake's matching created latency line,
with an arrival time 39,019 µs after the test start,
on the fake's clock.
The fake produced 10,981 µs of created latency.

From the CDC JSON, the conversion from tester user latency milliseconds
to tester observed latency microseconds gives 10,400 to 11,399,
which includes the created latency.

### Analysis context

The fake's job is to provide the data for an analysis like the above.
A real analysis would match tests by roughly aligned `pre_start` clocks,
not by the perfect matches above.

Checking the progress of the latency tests themselves
is done on the real computer
using the graph utility's console UI and its graph outputs,
from listening to the forwarded CDC data.
