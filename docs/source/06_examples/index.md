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

### Clock drift (optional details)

You can also often judge how much the microcontroller and USB clocks
are drifting from just looking at the queue and acknowledgments graph.
Reliable USB requires an accurate clock,
so the USB clock is a reasonable measure of real elapsed time.
The acknowledgments on the graph
are spaced apart by the computer's USB clock,
but are recorded and plotted on the microcontroller's clock.

With only a few sub intervals (colors in the press times line),
most of the presses in the graph occur near in time to their neighbors,
for those neighbors that are within the same sub interval (color).
As all that happens between two same-sub-interval neighbors
is one sample in each of the other sub intervals.
So between two presses colored light-blue,
there would be only one medium-blue and one dark-blue press.
So little real time will have elapsed for much clock drift to build up.

But this changes between sub intervals.
The first and last samples of a sub interval (color) occur
next to the first or last sample of the neighboring sub interval.
But one of them is near the very start of the total test run,
and the other is near the very end of the total test run.

If they plot in the same area of the queue and acknowledgment graph,
the difference between those `ack` times is the total clock drift
between the USB and microcontroller clocks over that period.
So that provides an easy slight underestimate of the clock drift
over the full test run.
Here, that's in the 100–200 microseconds range,
not enough to affect latency result validity,
which is measured in milliseconds.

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

