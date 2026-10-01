# HID to LED processing

Creating an accurate keypress-to-LED latency and recording it
is the fake's core job.

For new `#` or backspace keypresses:

-   The press goes to the first LED refresh tick where
    press arrival + delay ≤ tick.
-   The last press for a tick wins.
-   Any earlier press for that tick is logged as a `replaced_press` message.

At each refresh tick:

-   The press for that tick sets the LED pin.
-   The press's arrival time, key, and created latency are logged
    as a `press` message.

For an example, see the [Operation walkthrough](fake_operation.md).

## Pending LED tick plans

The refresh rules can be modeled as two pending LED tick plans.
Each tick plan has associated:

-   LED refresh tick time
-   Possibly a keypress
    -   arrival time
    -   key: `#` or backspace
    -   LED pin setting: on or off

If a new keypress can no longer affect the first tick plan,
that plan is locked and waits for the LED refresh tick.
That occurs at `refresh tick - INPUT_PROCESSING_DELAY_US`,
so the processing delay is also the budget for locking the plan
and preparing it to take effect at the next refresh tick;
that processing delay is at least 1 millisecond.

## Processing steps

All HID report arrivals are timestamped
so presses that can affect the LED have an arrival timestamp.

Any `#` or backspace press is retrieved from the HID report.

The press replaces any earlier press for the applicable tick,
even if they're the same key
or if the press wouldn't change the LED setting,
for simplicity.

The LED pin is set within 25 us of the tick time.

## Shared `ab` transition start event

The fake timestamps when the HID report arrives at its USB host,
and uses that as the start of the latency it creates.

The HID transfer and acknowledgment are hardware events
only a few microseconds apart,
so they're a shared start time for
comparing the created and observed latencies.
The fake timestamps the transfer,
and the tester timestamps the acknowledgment.
Neither timestamp is at the hardware event,
but they can be within a few microseconds.

## Timing

Refresh ticks fall on multiples of the interval from the
64-bit microsecond clock's zero,
as that simplifies interpreting timestamps in logs.
