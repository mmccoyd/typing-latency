# Monitor refresh start and period

These are optional details about how
the tester models the monitor refresh interval and
syncs with its start and optionally its period.

For casual tests using the default sample size,
these details can be skipped.
The default adaptive model should work well enough.
Even if the adaptive model fails, usually from an unsteady sensor,
the tester should still give reasonable results,
though the spread of the samples across the refresh interval might be uneven.

The adaptive refresh model can be turned off
by setting `kAdaptToMonitorRefresh` to false in
`tlt_firmware/lib/tlt_common/src/config.h`
and reflashing the firmware.
There are two cases where that might be desirable.
First, because of a very unstable sensor.
Second, to use a fixed sample timing
once a monitor's real refresh period, read from a JSON end message,
is added to the list of selectable Hz values.

For simplicity and trace visibility,
this discussion assumes
the computer CPU takes an unrealistic 2 milliseconds to decide what to display,
the GPU has a nominal refresh period of 10 milliseconds (100 Hz),
and the display panel's response takes roughly 6–10 ms to settle.
The graphs here are artificial examples, not real captures;
they're for describing the general shape of the reporting,
not the exact values or ranges.

## Planned sampling

Because each AB transition measurement cycle takes a long time,
the tester has a small sampling size.
So it can't rely on random keypress times creating a uniform
distribution over input times.
Instead, it plans its initial keypresses to manually create a
uniform distribution over the monitor's refresh interval.
That input distribution gives the keypress a uniformly varying amount of
time before the refresh-interval cutoff to complete the processing
the keystroke needs,
or to roll into the next refresh interval for more processing.
Doing that uniform sampling requires knowing the period of the
monitor's refresh interval.

## Ideal model

With enough pretest processing,
the tester could span the monitor's refresh interval
from just after the update until just before it.
This would create latencies from roughly 16 ms down to 6 ms,
taking 2 ms for CPU processing,
from 10 ms to none waiting to be displayed,
and roughly 4 ms for the panel to reach the
{ref}`B goal line<how-measure-latency-timing>`.

To better span the interval,
the tester divides it into subintervals of one third each.

-   The first transition to span the refresh interval
    takes just under 16 ms to appear.
    It's the rightmost trace in
    {numref}`fig-ideal-model`, in pale blue.
-   The second transition is the first press
    in the second subinterval,
    so it's stepped a third of the way across the interval
    and appears with a latency that much earlier in the graph.
    It's the rightmost medium-blue trace.
-   The third transition, the first in the third subinterval,
    is stepped a third again across the interval.
    It's the rightmost dark-blue trace.

Additional transition traces follow,
filling in each subinterval with decreasing latencies,
filling in the graph from right to left.

The trace for the last transition is the leftmost dark-blue trace,
with this ideal alignment to the monitor's refresh interval.
Its latency is just over 6 ms
as it completed the 2 ms CPU processing just in time
for the GPU's update period plus the panel's response curve.

% match-tab-width: draw this at the size of the tabbed sketches below,
% which a tab panel's border and padding make narrower than the page.
% See `_static/custom_styles.css`.

```{pikchr} 01_intro/refresh/ideal.pikchr
---
class: match-tab-width
align: center
name: fig-ideal-model
alt: >-
  Eighteen traces stepping from bright to dark,
  crossing the goal line at latencies from roughly 16 ms
  down to roughly 6 ms,
  in three bands of six: pale blue on the right,
  then medium blue, then dark blue on the left.
caption: >-
  With an ideal model of the monitor's refresh interval,
  the presses span it evenly,
  from the first press at the right
  to the last at the left.
---
```

## Static model

The simple static model uses the user-selected Hz for the period
and syncs the start once with the observed `B` goal line crossing.
The tester observes a few of those crossings and syncs to them
before the timed transitions are started.

For this model,
the graph usually shows two changes from the ideal one:
the transition color bands are rotated out of phase from the ideal model,
and the subinterval spans either have gaps between them or overlap.

For casual tests, this still puts at least three measurement points
across the refresh interval, so it produces meaningful results.
But they may have distribution artifacts that can be avoided with
a better fit model,
artifacts that would reflect the measurement method, not the
system being measured.
Each latency is still accurate based on when the key was pressed,
but the press times can clump in different parts of the refresh interval.

In illustrating this model,
it's assumed that the start sync placed
the first transition's `B` goal line crossing
one sixth of the way from the end of the monitor's refresh interval.
Each example test has 100 Hz selected
and measures 18 transitions, roughly half a second apart.

::::{tab-set}

% "Period" is left off the tab titles as the text says it,
% and it gets cumbersome.

:::{tab-item} Real > selected

If the real period is a little longer than the selected Hz gives,
the traces are spaced closer together than will span each subinterval,
leaving an unsampled gap between the subintervals.

The offset start wraps two dark-blue transition traces
from short to long latencies.

```{pikchr} 01_intro/refresh/hz_once_longer.pikchr
---
align: center
name: fig-once-longer
alt: >-
  Eighteen traces stepping from bright to dark,
  in pale, medium, and dark blue bands with visible gaps between them.
  Two dark-blue traces are wrapped to the right of the pale band.
caption: >-
  Synced once, real period a little longer than the user's Hz:
  gaps open between the subintervals.
  Real refresh is 99.992 Hz (every 10,000.8 µs),
  80 ppm slower than the selected 100 Hz.
---
```
:::

:::{tab-item} Real >> selected

If the real period is much longer than the selected Hz gives,
each subinterval collapses into a tight clump,
with wide gaps that no press sampled.

The offset start no longer wraps some dark-blue transition traces
from short to long latencies.

```{pikchr} 01_intro/refresh/hz_once_much_longer.pikchr
---
align: center
name: fig-once-much-longer
alt: >-
  Eighteen traces stepping from bright to dark,
  collapsed into three tight clumps of pale, medium, and dark blue,
  with wide gaps between them.
caption: >-
  Synced once, real period much longer than the user's Hz:
  the subintervals collapse into clumps.
  Real refresh is 99.972 Hz (every 10,002.8 µs),
  280 ppm slower than the selected 100 Hz.
---
```
:::

:::{tab-item} Real < selected

If the real period is a little shorter than the selected Hz gives,
the subinterval's traces overlap at their borders,
oversampling there.

The offset start wraps three dark-blue transition traces
from short to long latencies.

```{pikchr} 01_intro/refresh/hz_once_shorter.pikchr
---
align: center
name: fig-once-shorter
alt: >-
  Eighteen traces stepping from bright to dark,
  in pale, medium, and dark blue bands that overlap slightly at their borders.
  Three dark-blue traces are wrapped among the pale band at the right.
caption: >-
  Synced once, real period a little shorter than the user's Hz:
  the subintervals overlap at their borders.
  Real refresh is 100.013 Hz (every 9,998.7 µs),
  130 ppm faster than the selected 100 Hz.
---
```
:::

:::{tab-item} Real == selected

If the real period matches what the selected Hz gives,
the spacing matches the ideal model,
shifted by the sync's sixth of an interval.

The offset start wraps two dark-blue transition traces
from short to long latencies.

```{pikchr} 01_intro/refresh/hz_once_equal.pikchr
---
align: center
name: fig-once-equal
alt: >-
  Eighteen traces stepping from bright to dark,
  evenly spaced in pale, medium, and dark blue bands.
  Four dark-blue traces are at the far left
  and two are wrapped to the right of the pale band.
caption: >-
  Synced once, real period equal to the user's Hz:
  even spacing so even sampling, shifted by the sync.
  Real refresh is 100.000 Hz (every 10,000.0 µs),
  the same as the selected 100 Hz.
---
```
:::

::::

## Why sync to the `B` goal crossing

The `B` goal line crossing is a useful start time for the tester because,
while it doesn't match the start of the GPU's refresh interval,
it's offset by a constant time from it.
Starting the keypresses at a consistent point in the
GPU's refresh interval
creates a consistent
brightness trace color banding (pale, medium, and dark blue)
across similar tests,
which makes it easier to compare graphs.

The time between when the GPU starts its updates
and when the tester sees the crossing of the `B` goal line
is consistent if four things are true.

-   The monitor must be using a fixed monitor refresh rate.
-   The monitor must be using native resolution.
-   The `A` and `B` brightness must be fixed values.
-   The sensor position must be fixed.

If those are true,
everything between the GPU starting to send the frame
and the microcontroller time stamping the brightness that crosses the `B` goal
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

## Adaptive model

Instead of the static model, the tester defaults to an adaptive one.
In the adaptive model,
each pass resyncs the refresh interval start
to the prior pass's `B` goal line crossing.
It also builds a least-squares fit
of the `B` goal line crossings from several prior passes,
after removing outlier crossings.
If that fit is good enough,
the tester syncs to that fit's start and period each pass,
instead of just to the prior pass's crossings.

After a tester reboot or a change to the user-selected Hz,
the first pass of the adaptive model
is exactly like the static model's first pass.
It uses the brief pre-start pass's `B` goal crossing
to set the refresh start.

The adaptive period fit pays off with a monitor
whose refresh period differs from its nominal one.
Examples are a nominally 120 Hz monitor
that refreshes at 119.88 Hz,
a 1,000 ppm difference in the rate,
or 165 versus 164.96 Hz, a 242 ppm difference.
Many monitors have a nominal refresh that differs from their real one,
and they vary in how they're off.
The tester's Hz selection list defaults to just a few common nominal Hz values
to make user Hz selection easier;
the adaptive fit finds the exact value.

Recovering the refresh rate from observation only works well if the sensor
is stable.
Sensor movement up or down changes what part of the screen is viewed,
so how far into the monitor's refresh is being watched
and how much of the brightness being changed is seen.
Up and down sensor movement creates an inaccurate view of the refresh rate,
and that inaccurate rate causes bad adaptive sample spacing.
If needed, the adaptive fit can be turned off as described above.

These examples use the "Real >> selected" mismatch from the static model,
where the real refresh is 99.972 Hz (every 10,002.8 µs),
280 ppm slower than the selected 100 Hz.
With the static model, that mismatch collapsed the traces within each
subinterval band into one clump.

### Adaptive when period fit isn't good enough

If the adaptive model only resyncs to the refresh start,
the traces are evenly spaced within each subinterval
(each display color),
but the spacing between subintervals is uneven.

This is always the case for the first few passes
after a device boot or a user Hz change,
before the fit has enough crossings.
It also happens
for a whole test when the sensor is too unsteady for a close fit
or the selected Hz is more than 1,500 ppm off.
This example keeps the 280 ppm mismatch so it
compares with the figures before and after it.

Resyncing fixes only the refresh interval start,
and only once per pass.
The tester still plans from the selected period.
Each press lands earlier (or later) in the real refresh interval than planned,
so it has more (or less) latency.
It lands off by the error per refresh
(here 2.8 µs)
times the number of refreshes
(here about 49 refreshes or 137 µs per transition)
that have passed since the resync.

The resync lands near the prior pass's middle press,
so the pale press is two transitions past it,
the medium press three, and the dark press four.
Every pass, the pale press lands about
275 µs off (2 × 137),
the medium about 410 µs (3 × 137),
and the dark about 550 µs (4 × 137).

The same offset every pass keeps each band evenly spaced,
but with the press happening earlier,
each latency band shifts further right than the one before.
That narrows the pale-to-medium and medium-to-dark gaps.
Because the final dark-blue transition (the second from the right)
has more latency than it should,
it has a larger gap to the pale-blue transition
that started the test (the rightmost pale-blue transition).

That uneven spacing changes the histogram,
a change that reflects the testing method
instead of what the computer system is doing.
The gaps also make it more difficult to visually match
legitimate outlier latencies
back to the gap they left in the base latency refresh interval.

```{pikchr} 01_intro/refresh/adaptive_resync_only.pikchr
---
class: match-tab-width
align: center
name: fig-adaptive-resync-only
alt: >-
  Eighteen traces stepping from bright to dark,
  in pale, medium, and dark blue bands,
  each evenly spaced within that band.
  The gaps are narrower between the pale and medium bands and
  the medium and dark bands
  than between transitions within a band.
  Two dark-blue traces are wrapped to the right of the pale band.
  The gap is wider between the dark and pale bands.
caption: >-
  Adaptive model, resyncing the start each pass but never adopting
  a period fit.
  The traces within each subinterval stay spread,
  covering most of the monitor's refresh interval.
  But the gaps between subintervals are uneven.
---
```

### Adaptive learning the period fit

If the fit of the period is good
and within 1,500 ppm of the user-selected period,
the fit's start and period are adopted after the third pass.
If the real and user-selected periods were far apart,
this produces a small shift in the sampling
as the sampling adjusts to the new period.

```{pikchr} 01_intro/refresh/adaptive_initial.pikchr
---
class: match-tab-width
align: center
name: fig-adaptive-initial
alt: >-
  Eighteen traces stepping from bright to dark,
  in pale, medium, and dark blue bands at near even spacing.
  In each band the step between the third and fourth trace from the right
  is wider than the others.
  Two dark-blue traces are wrapped to the right of the pale band.
caption: >-
  Adaptive model adopting a fit on the first test with a new
  user-selected Hz.
  The fit is adopted at the end of the third pass,
  which causes an uneven step inside each subinterval.
---
```

### Adaptive using earlier period fit

For subsequent tests,
the sampling starts out with the fit
adopted from an earlier test,
unless the user Hz selection is changed.
Assuming the monitor is the same,
the following tests should have a consistent sampling
from the start of the test,
shifted only by the pretest sync to the
observed crossings of the `B` goal line.

```{pikchr} 01_intro/refresh/adaptive_following.pikchr
---
class: match-tab-width
align: center
name: fig-adaptive-following
alt: >-
  Eighteen traces stepping from bright to dark,
  evenly spaced in pale, medium, and dark blue bands.
  Four dark-blue traces are at the far left
  and two are wrapped to the right of the pale band.
caption: >-
  Adaptive model for a following test on the same monitor
  starts from a prior test's fit.
  The period is right from the first press,
  so the spacing is even from the start.
---
```
