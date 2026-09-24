# Monitor refresh start and length

These are optional details about how
the tester matches itself to the monitor refresh:
syncing with its start on every test
and optionally with its length.

## Syncing to the refresh start

Before each test,
the tester sets the start of the refresh interval,
using when it sees the `B` goal line crossed in an untimed `AB` transition.
It uses that anchor to plan its keypresses across the refresh interval.
The `B` goal line crossing is
offset by a constant time from when the GPU starts its update,
but it still serves as a useful start time for the tester.
Starting the keypresses at a consistent point in the
GPU's refresh interval
creates a consistent
brightness trace color banding (white, light-blue, dark-blue)
across similar tests,
which makes it easier to compare graphs.

The time between when the GPU starts its updates
and when the tester sees the cross at the `B` goal line
is consistent if four things are true.

-   The monitor must be using a fixed monitor refresh rate.
-   The monitor must be using native resolution.
-   The `A` and `B` brightness must be fixed values.
-   The sensor position must be fixed.

If those are true,
everything between the GPU starting to send the frame
and the microcontroller time stamping the brightness that crosses the `B` goal,
takes a fixed time.
Each task between
the GPU starting its refresh interval update
and the tester seeing the change
takes time that's consistent enough for the tester:

-   The GPU streams the frame line by line to the monitor.
-   The monitor processes for color correction, etc.
-   The panel shifts the brightness of the pixels in that area.
-   The sensor measures the light.
-   The ADC converts to a number.
-   The microcontroller stores the time the brightness was seen.

## Refresh length and mismatched clocks

The quality of the latency results
is affected by the expected
mismatch between the GPU's clock (used for monitor refresh)
and tester's clock (used to distribute keypresses).

For casual tests with the default sample size,
the length details can be skipped.
The tests are short enough that the mismatch between the two clocks
doesn't matter.
Just cycle the refresh Hz to your monitor's listed refresh and run the test.
If your monitor's listed refresh isn't in the list,
add it in the configuration file,
`tlt_firmware/lib/tlt_common/src/config.h`,
and flash a new firmware.

Because of how long each `AB` transition measurement cycle takes,
the tester has a small sampling size.
So it can't rely on random keypress times creating a uniform
distribution over input times.
Instead, it plans its initial keypresses to manually create the
uniform distribution over the refresh interval.
That input distribution gives the keypress a uniformly varying amount of
time before the refresh-interval cutoff to complete the processing
the keystroke needs,
or to roll into the next refresh-interval for more processing.
Doing that uniform sampling requires knowing the refresh interval width
or its rate.

With a fixed monitor refresh rate,
the GPU sends monitor updates at a regular cadence,
timed with the GPU clock.
The tester times its keypresses to evenly span, and thus sample,
the monitor refresh interval,
using the microcontroller clock.
Those two clocks will have different rates (as will the USB clock).
So frames sent using the GPU clock at exactly 100.000 Hz (every 10,000 us)
may show up by the tester's clock at 99.995 Hz (every 10,000.5 us),
50 ppm off.

For long tests,
the difference in clock rates
means keypresses don't happen in the refresh interval where they
were intended,
creating an uneven sampling distribution over the refresh interval.
Each of the "split in three" sub-parts of the refresh interval
either collapse narrower or expand and overlap partly.
That creates a tool-induced spiky sampling distribution and histogram,
which make interpreting the distributions challenging.
Each latency is still accurate based on when the key was pressed,
but the press times clumped in different parts of the refresh interval.

A larger sample size test (n = 240) without rate correction
shows the common result.

```
---
name: fig-configured-rate
alt: >-
  The pale blue, blue, and dark blue colored sub-interval bands
  of brightness traces are contracted to about 50% of the space
  in their part of the refresh interval,
  leaving the other 50% unsampled.
  The histogram shows three matching high spikes and empty valleys.
---

Without addressing the clock rate difference between the GPU
and the microcontroller,
sampling within the refresh interval distorts for larger sample sizes,
the three sub-intervals of the refresh-interval
collapse toward thinner columns, as here, or expand and overlap,
oversampling some areas and undersampling others.
The histogram is spiky as a result.
```

The resulting latency distribution has some outliers,
below and above the apparent core range,
but they're hard to interpret because of the uneven
refresh interval sampling.

A more accurate tester clock's view of the
refresh interval can be created from the prior test's
timestamps of when the brightness reached the `B` goal line.
That crossing is the same one the start sync uses.
If the tester uses that observed refresh rate,
and if that rate better matches the observed rate for the new test,
a cleaner, more interpretable distribution is created.
The tester introduced sampling artifacts have been reduced.

```
---
name: fig-observed-rate
alt: >-
  The pale blue, blue, and dark blue colored sub-interval bands
  each fill their part of the refresh interval.
  The histogram is flat for that region and shows a small distinct tail.
---

With the assumed refresh rate set to the rate observed in the first
test, the refresh interval is now uniformly sampled.
That uniform sample creates a flatter histogram across the base refresh
interval, making the latency tail easier to distinguish and reason about.
```

Recovering the observed refresh rate only works well if the sensor is stable.
The sensor movement up and down changes what part of the screen is viewed,
so how far into the monitor's refresh is being watched
and how much of the brightness being changed is seen.
Up and down sensor movement creates an inaccurate view of the refresh rate,
and that inaccurate rate causes bad sample spacing in the next test.
So adapting to the prior run's observed refresh interval
is a tentative solution for longer sampling runs.

Adapting to the observed refresh interval is turned off by default in
`kAdaptToMonitorRefreshLength` in the firmware configuration in
`tlt_firmware/lib/tlt_common/src/config.h`,
as that's the better choice for handheld sampling.
When doing larger sampling, the sensor should be braced and
`kAdaptToMonitorRefreshLength` set to `true`.

There are limits to this approach,
n = 240 was about the limit for this microcontroller and GPU match,
with the tester's sampling frequency.
But better more adaptive alignments would be possible.

### Visualizing mismatched refresh interval lengths

This is a simplified view of
how inaccurate vs. accurate refresh interval lengths show up,
as seen with the microcontroller's clock.
The detections are closer than with the latency tester,
and time is plotted left to right, with 1 ms per column.
An arbitrary time zero is chosen,
and will be the start of the first refresh interval.

These might be the detected times that the brightness changes.

```
0123456789...
....b..b.....b........b..b.
```

If 4 ms is used as the refresh interval and marked,
they line up as:

```
012345678...
....b..b.....b........b..b.
|   |   |   |   |   |   |
```

Folding those intervals vertically on top of each other,
and discarding intervals with no detection,
creates:

```
0123
b...
...b
.b..
..b.
.b..
```

Which don't place the detections in a consistent slot after the refresh.
Only two of five land together.
So the refresh interval isn't 4 ms.

A 3 ms refresh interval lines up as:

```
0123456...
....b..b.....b........b..b.
|  |  |  |  |  |  |  |  |
```

Folding it creates:

```
012
.b.
.b.
.b.
.b.
.b.
```

Five of the five line up together,
putting the detections in a fixed offset after the refresh.
So 3 ms is the observed refresh interval,
on the microcontroller's clock.

Looking back at the 4 ms test,
the detections move back one column, `1 ms = 4 ms - 3 ms`,
for each *real* interval between them, wrapping around at the ends.

