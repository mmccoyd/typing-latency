# Timing model and the HID graph

The latency tester interacts with three clocks.
This describes how they interact, how the tester schedules its press events,
and what the HID queue/ack graph shows about that.

## Clocks involved

A run touches three independent time bases:

-   **Device clock** — the microcontroller's `micros()`, driven by the board's
    crystal.
    Everything the firmware schedules (`delay`, `delayMicroseconds`,
    `RefreshDelay`) is measured here.
-   **USB poll clock** — the host polls the HID endpoint once per 1 ms USB
    frame (`usb_hid.setPollInterval(1)`).
    A queued report is collected at the next poll,
    when `tud_hid_report_complete_cb` fires.
    We never observe the frame marker (SOF) directly;
    we time that poll completion.
    This clock is the host's, not the device's.
-   **Monitor refresh** — the screen's real refresh interval.
    The firmware never measures it;
    it *assumes* a rate the user selects
    (`kMonitorHzOptions`, default options include 100 Hz) and treats the first
    timed transition as the interval start.

The device and host crystals are independent,
so the poll clock drifts slowly against the device clock.
In practice, it's tiny:
on a Tiny 2350, about 150 us across a 30-transition run
(~10 ppm, ~5 us per `AB` transition).
The HID graph makes this drift directly visible (see below).

## How presses are scheduled

`Sampler::Run` (in `tlt_common/src/sampler.cpp`) times the AB first-key presses.
There are `kABTransitionsToTime = kSubIntervals * kPasses` of them,
default `3 * 10 = 30`.

`RefreshDelay` spreads them evenly across the assumed refresh interval:

-   `SetStart()` stamps the device-clock time that counts as refresh offset 0.
-   `DelayUntil(pass, sub)` busy-delays until the target offset
    `sub * sub_width + pass * pass_offset` within the interval.

At 100 Hz that's a 10,000 µs interval, handy for thinking through the clock
interactions.
The default testing uses 3 sub-intervals and 10 passes,
so 3,333 µs sub-intervals, and a 333 µs pass offset,
so consecutive timed presses step ~333 µs through the interval.
The example captures under
`docs/source/_static/examples/` show exactly this: `sub_interval` cycles
0,1,2 and `hid_press_que_from_refresh_us` walks 7, 338, 670, 1004, … .

Before the first timed press,
a uniform random wait of up to `kPreStartJitterMaxUs` (two USB poll frames)
shifts `SetStart` (`board_.DelayRandomMicros`).
This decorrelates the press schedule's phase from the host's poll,
so each run samples the 0-1 ms poll delay at a fresh random offset.
Without it, the schedule would anchor through whole-millisecond settle delays
to a prior poll-driven `ack` and keep a fixed poll phase,
creating an identical acknowledgment pattern on every run, board, and host.

## What the HID graph shows

`graph/hid.py` plots, per transition, two points joined by a line:

-   `press` — `hid_press_que_from_refresh_us`,
    the press offset within the stacked refresh intervals
    (colored by sub-interval).
    Captured just before the USB-queue call,
    using the microcontroller's microsecond clock.
-   `ack` — `press + hid_press_ack_from_press_us`,
    the `ack` offset within the stacked refresh intervals.
    Captured in the `ack` callback,
    using the microcontroller's microsecond clock.

So the press row is the evenly spread schedule, and the `ack` row shows how far
past each press the host's next poll landed.

### Reading clock drift off the `ack` row

The `acks` land on the host's 1 ms poll grid,
folded into the assumed refresh window (ten ticks for a 100 Hz / 10 ms window).
Most ticks collect three or four `acks` that pack tightly.

Some seams between sub-intervals are tidy,
and don't tell us much about total clock drift.
The last few presses from one sub-interval all link to
one tight cluster of `ack` times,
and the first few presses for the next sub-interval all link to
the next tight cluster of `ack` times.

Seams that instead share an `ack` region give an easy-to-read
estimate of the total clock drift over the run.
The `acks` for the last few presses of the earlier sub-interval
share a semi-tight area of `ack` times with
the `acks` for the first few presses from the later sub-interval.
As they span more wall time, the ~10 ppm drift fans them apart further.
And as they come from the early and late stages of the full run,
the time gap between them is a slight underestimate of the
total clock drift for the run.
The sweep from low-to-high across each sub-interval creates this.

The pre-start jitter moves where this `ack`-region sharing seam lands
from run to run.
The user-facing version of this explanation is in `docs/source/06_examples/`.
