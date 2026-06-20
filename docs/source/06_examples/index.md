# Examples

Here are a few example graphs showing
clean results,
a busier machine with a cursor brightness boost mid-typing, and
sensor movement.
For cleaner examples and as a baseline,
these use Neovim but with no plugins nor user config,
so `neovim -u NONE scratch`.

<!-- vale Google.Headings = NO -->

## Clean graph

<!-- vale Google.Headings = YES -->

Most laptop screens have a 60 Hz refresh interval as seen in the
[basic use](../04_use/basic) walkthrough.
But a 100 Hz refresh interval lets us illustrate two things.

```{image} /_static/examples/backspace1.png
:width: 600px
:align: center
:class: dark-light
:alt: Graph result showing tight 28 to 38 ms range of latencies.
```

First, the shorter monitor refresh interval
reduces the average latency contribution from the refresh interval to
5 ms from 8.4 ms.
The band that the early to arrive latencies fall in is narrower
at 10 ms (one second divided by 100) instead of 16.7 ms.

Second,
the bottom USB queue and acknowledgment graph is less cluttered
in how the acknowledgments show up.
That graph plots all the monitor refresh intervals on top of each other
to show where the keypress queuing and acknowledgments occur
relative to the monitor refresh interval.
With a 60 Hz monitor, the monitor refresh interval is 16.67 ms,
which doesn't combine cleanly with a USB polling interval of 1 ms.
The USB polling occurs three times in every overlaid millisecond of the
monitor refresh intervals.

With a 100 Hz monitor, the monitor refresh interval is 10.00 ms,
so we get only one USB polling event per millisecond of the overlaid graph.
This doesn't affect the results,
but it makes a clearer graph for understanding the device queuing vs.
computer acknowledging part of the typing process.

If the acknowledgment times plot tightly on top of each other,
as in the graph here,
it also suggests that the microcontroller clock is fairly accurate.
The acknowledgments are spaced apart on the computer's USB clock, but
are recorded and plotted on the microcontroller's clock.
If those plots don't drift, it suggests that the clocks share a common
rate.
As USB requires an accurate clock, the tight clustering seen here suggests
that the microcontroller's clock rate is accurate.

## Busier machine

Changing to the `backspace3` pattern, but leaving everything else the same,
concentrates a little more work for the computer
at the time when it's trying to display the typing.

This pattern covers a wider typed area,
so the deletions start further away from the sensor
and take longer to reach it.
That adds some initial delay.
The update window here is 10 ms wide, yet the latencies span 25 ms.
So some get extra delays that others don't.
The brightness trace sub-interval coloring of
white to light blue to dark blue,
helps in separating out the two sets of delay groups.
On the brightness values,
it looks as if the cursor's brightness entered into the sensor's field,
thus raising the brightness,
before the next keypress deleted the character under the sensor,
thus dropping the brightness toward the final expected brightness.

```{image} /_static/examples/backspace3.png
:width: 600px
:align: center
:class: dark-light
:alt: Graph result showing many latencies shifted to longer values.
```

## Sensor movement

The tester assumes that the sensor isn't moving.
If the sensor moves too much during the test,
the precalculated B goal line will be reached earlier, later, or never.
For this example,
we let the tester create its AB baseline
and measure several AB transitions.
Then we slowly moved the sensor
toward the empty line above where the tester was typing.

At first, that just reports slightly faster latencies,
as the AB change is starting much closer to the final brightness value.
But eventually, the measured brightness starts past the B goal brightness.
So as soon as the tester looks at the brightness values,
it decides the typing reached the screen.
Which is wrong; the sensor is no longer looking where the tester is typing.

This graph also illustrates why sampling is split into three sub intervals.
The first few tests roughly span the full monitor refresh window,
with additional tests filling in between them.
So when we drift away, as here, or, more typically, when some process starts up
and slows all our typing,
we already have a decent sampling of the original range of latencies.
If it were some added processing change we would also get a decent
spread of the latency range while that extra process was running.
If some typing is randomly delayed, but others aren't,
we should get a decent spread of the latencies both with and without
the extra delay.
If it matters,
the display coloring by sub interval helps to tease out which results belong in
which set.

```{image} /_static/examples/moved_sensor.png
:width: 600px
:align: center
:class: dark-light
:alt: Graph result showing starting brightness shifting toward and past B goal line.
```

Sensor movement could also cause the expected change to never be seen.
Such with a pattern that adds to the screen,
sensor movement away from the typed area will cause the changes
added brightness to never be seen,
returning a latency at the maximum delay the tester checks at.

Small sensor jitter that oscillates around the established spot,
from holding the sensor mostly but not fully steady,
will show up as noise.
As long as there is enough brightness separation between `A` and `B`,
they won't significantly affect the latency results.

If you get very low or very high latency, check the graph view for sanity.
Bogus results are fairly obvious,
but our list of future improvements includes
aborting a test if returning to A doesn't restore its expected brightness.

