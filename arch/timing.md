# Timing model and the HID graph

The latency tester interacts with three clocks.
This describes how they interact, how the tester schedules its press events,
and what the HID queue/ack graph shows about that.

## Clocks involved

A latency test touches three independent time bases:

-   **Device clock**: the microcontroller's `micros()`,
    driven by the board's crystal.
    Everything the firmware schedules (`delay`, `delayMicroseconds`,
    `RefreshDelay`) is measured from this.
-   **USB poll clock**: the host's clock, used to poll the
    HID endpoint once every 1 ms USB frame (`usb_hid.setPollInterval(1)`).
    A queued HID report is collected at the next poll.
    The tester uses the device clock to timestamp
    that poll in a USB interrupt handler (`StampHidAck`),
    and captures the poll's frame marker (SOF),
    a part of the USB poll clock.
    The tester reports its timestamp and the host's SOF
    in the `ab` transition report, as the host acknowledgment of the keypress.
-   **Monitor refresh**: the screen's real refresh interval, driven by
    the GPU's clock.
    The firmware begins with the rate the user selects
    (`kMonitorHzOptions`, whose default options include 60 Hz and 100 Hz).
    It sets the refresh interval start
    from a set of untimed sync transitions,
    and updates the refresh interval start, and eventually the length,
    after every pass from the observed
    `AB` transition `B` goal line crossings.
    (See `docs/source/01_intro/monitor_refresh.md`.)

The device and host crystals are independent,
so the poll clock drifts slowly against the device clock.
In practice, it's tiny:
on a Tiny 2350, about 150 μs across a 30-transition run
(~10 ppm, ~5 μs per `AB` transition).
The HID graph makes this drift directly visible (see below).

## How presses are scheduled

`Sampler::ABSampler::Sample` (in `tlt_firmware/lib/tlt_common/src/sampler.cpp`)
times the AB first-key presses.
There are `kABTransitionsToTime = kSubIntervals * kPasses` of them per test,
default `3 * 10 = 30`.

`RefreshLattice` holds the refresh interval start and length,
and `RefreshDelay` spreads the presses evenly across it:

-   `RefreshLattice::set_start()` stamps the device-clock time that counts as
    refresh offset 0.
-   `RefreshDelay::DelayUntil(pass, sub)` delays until the target offset
    `sub * sub_width + pass * pass_offset` within the interval.

Using 100 Hz gives a 10,000 μs interval, which is a handy interval
for thinking through the clock interactions.
The tester default uses 3 subintervals and 10 passes,
so subintervals of 3,333 μs (10,000 / 3),
with consecutive presses within a subinterval stepping
~333 μs (3,333 / 10) from each other.
The example capture under
`docs/source/_static/examples/tidy.json` shows exactly this:
`subinterval` cycles 0,1,2 and `hid_press_que_from_refresh_us` walks:

```
subinterval 0:   17,  352, 683, …
subinterval 1: 3349, 3682, …
subinterval 2: 6685, 7014, …
```

Before the first timed press,
a full pass of untimed AB transitions is run
to observe when the monitor refresh interval occurs.
Those untimed `B` goal line crossings
set the start of the refresh interval for the first timed transitions
(using `RefreshModel::SeedStart()` and `EndSync()`).
This starts the spanning of the refresh interval
at a reproducible offset from the GPU's start of the refresh interval.

## What the HID graph shows

`src/typing_latency/graph/hid.py` plots, per transition,
two points joined by a line:

-   `press`: (`hid_press_que_from_refresh_us`)
    the press offset within the stacked refresh intervals
    (colored by subinterval).
    Captured just before the USB-queue call,
    using the microcontroller's clock.
-   `ack`: (`press + hid_press_ack_from_press_us`),
    the `ack` offset within the stacked refresh intervals.
    Captured in the USB interrupt handler,
    using the microcontroller's clock.

So the press row is the evenly spread schedule, and the `ack` row shows how far
past each press the host's next poll occurred.

### Reading clock drift off the `ack` row

The `ack` times land on the host's 1 ms poll grid,
folded into the refresh window (ten ticks for a 100 Hz / 10 ms window).
Most ticks collect three or four `ack` times that pack tightly.

Some seams between subintervals are tidy,
and say little about total clock drift.
The last few presses from one subinterval all link to
one tight cluster of `ack` times,
and the first few presses for the next subinterval all link to
the next tight cluster of `ack` times.

Seams that instead share an `ack` region give an easy-to-read
estimate of the total clock drift over the run.
The `ack` times for the last few presses of the earlier subinterval
share a semi-tight area of `ack` times with
the `ack` times for the first few presses from the later subinterval.
As they span more wall time, the ~10 ppm drift fans them apart further.
And as they come from the early and late stages of the full run,
the time gap between them is a slight underestimate of the
total clock drift for the run.
The sweep from low-to-high across each subinterval creates this.
