# Examples

Here are a few example graphs showing:
tidy results,
a latency tail from more editor processing,
longer reported latencies from a multi-key pattern, and
shorter reported latencies from sensor position drift.
For clean examples and as a baseline,
most of these use Neovim but with neither plugins nor user config,
specifically `nvim -u NONE scratch`.
These are from a responsive, but not latency-tuned, machine.

All the graphs have the same structure:

```{include} /01_intro/_graph_structure.md
```

<!-- vale Google.Headings = NO -->

## Tidy latency

<!-- vale Google.Headings = YES -->

Most laptop screens have a 60 Hz refresh rate as seen in the
[basic use](../04_use/basic) walkthrough.
But a 100 Hz refresh rate lets us illustrate two things.

```{figure} /_static/examples/tidy.png
---
width: 600px
align: center
name: fig-tidy
class: dark-light
alt: >-
  Latencies form one tight cluster,
  labeled 18, 23, and 28 milliseconds
  for the minimum, median, and maximum.
  The brightness traces fall
  together between about 18 and 28 milliseconds. In the bottom panel the
  presses spread evenly across the 10 millisecond interval, with adjacent
  press plots sharing a single ack plot.
---

With a 100 Hz screen, the minimal latency span is tighter, at 10 ms.
The ack graph is also tidier,
with only one USB poll plot per millisecond of the overlaid refresh intervals,
except where the clock drift shows.
```

First, the shorter monitor refresh interval
reduces the average latency contribution from the refresh interval to
5 ms from 8.3 ms.
The earliest latencies are spread across a 10 ms monitor refresh window
(one second divided by 100)
instead of a 16.7 ms monitor refresh window.

Second,
the bottom USB queue and acknowledgment graph is less cluttered
in how the acknowledgments show up.
That graph plots all the monitor refresh intervals on top of each other
to show where the keypress queuing and acknowledgments occur
relative to the monitor refresh interval.
With a 60 Hz monitor, the monitor refresh interval is 16.7 ms,
which doesn't combine cleanly with a USB polling interval of 1 ms.
At 60 Hz, the USB polling occurs three times
in every overlaid millisecond of the monitor refresh intervals.

With a 100 Hz monitor, the monitor refresh interval is 10.00 ms,
so we get only one USB polling event per millisecond of the overlaid graph.
This doesn't affect the results,
but it makes a clearer graph for understanding the device queuing vs.
computer acknowledging part of the typing process.

### Latency tester clock drift (optional details)

You can also often judge how much the microcontroller and USB clocks
are drifting from just looking at the queue and acknowledgments graph.
Reliable USB requires an accurate clock,
so the USB clock is a reasonable measure of real elapsed time.
The acknowledgments on the graph
are spaced apart by the computer's USB clock,
but are recorded and plotted on the microcontroller's clock.

With only a few subintervals (colors in the press times line),
most of the presses in the graph occur near in time to their neighbors,
for those neighbors that are within the same subinterval (color).
All that happens between two same-subinterval neighbors
is the delay of one sample in each of the other subintervals.
So between two presses colored pale-blue,
there would be only one medium-blue and one dark-blue press.
Thus, little real time will have elapsed for clock drift to build up.

But this changes between subintervals.
One such neighbor is near the very start of the total test run,
and another is near the very end of the total test run.
For example, looking near 7 ms in the graph,
the last medium-blue sample is near the end of the run,
while the first dark-blue sample, its neighbor to the right,
is near the very start of the test run.
This is because each subinterval is filled in from earlier to later, left to right.

If such neighbors plot in the same area of the queue
and acknowledgment graph,
the difference between those `ack` times is the total clock drift
between the USB and microcontroller clocks over that period.
So that provides an easy slight underestimate of the clock drift
over the full test run.
Here, seen around 7 ms, the drift is around 0.2 ms,
not enough to affect the latency result validity.

## Latency tail

Expanded input processing, such as checking spelling or grammar,
or other machine activity
can stretch out the latency distribution.
This is more realistic than the carefully tidy one above,
but its extent depends on the system stack and tools being used.

This shows a modest latency expansion from
editing Markdown with a normal editor configuration,
while playing a video.
Repeatedly making the same `backspace1` change to a line, `...#▏` → `...▏`,
doesn't vary the conditions the way typing a variety of characters would.
But the expanded load still drags out the latency distribution,
not just moves its center.

```{figure} /_static/examples/tail_from_markdown.png
---
width: 600px
align: center
name: fig-tail
class: dark-light
alt: >-
  The histogram shows a ragged cluster from 18 to 28,
  then a tail through 36.
  The latencies are labeled 18, 25, and 36
  for the minimum, median, and maximum.
---

With a normal editor configuration and a mild system load,
several latencies shift higher, to the next monitor refresh interval.
```

(ex-multi-key-patterns)=
## Multi-key patterns

Using a multi-key pattern,
such as `backspace3` `###▏` → `▏`,
adds a latency measurement artifact from the pattern setup,
while the system hasn't changed.
Multi-key patterns will give results with a less careful sensor
placement,
but those results likely don't measure where the first change appeared,
the first key's latency.
The default multi-key patterns cover a wider typed area,
and the change starts at the beginning or the end of that area.
So if the sensor is placed at the center of the pattern,
the change takes longer to reach the sensor.
That adds some initial delay.

The update window here is still 10 ms wide, yet the latencies span 26 ms.
One update got lucky,
appearing in the normal latency range.
For the longer measured latencies,
it looks as if the cursor's brightness entered into the sensor's field,
thus raising the brightness,
before the next keypress deleted the character under the sensor,
thus dropping the brightness toward the final expected brightness.

```{figure} /_static/examples/multikey_patterns.png
---
width: 600px
align: center
name: fig-multikey
class: dark-light
alt: >-
  The histogram has one isolated bar at 23 milliseconds and a cluster from
  39 to 49.
  The latencies are labeled 23, 43, and 49 for the minimum, median, and
  maximum.
  In the middle panel the brightness first rises from 213 to
  240 before falling to about 60, except for one trace that falls straight
  down without rising.
---

The `backspace3` pattern first brightens the sensor area before darkening it,
putting most of the measured latencies between 39 and 49 ms.
One transition skipped the rise and reports a truer 23 ms,
within the single-key latencies of {numref}`Fig. %s <fig-tidy>`.
```

(ex-sensor-drift)=
## Sensor location drift

The tester assumes that the sensor's physical location doesn't move very far
during the test.
If the sensor moves too far from where the start-of-test `A` and `B`
brightness ranges were measured,
the precalculated `B` goal line will be reached
instantly, earlier, later, or never.
For this example,
we let the tester create its AB baseline
and measure a few AB transitions.
Then we slowly moved the sensor
toward the empty line above where the tester was typing.

For a bright-to-dark transition,
an effect of that sensor movement is to
move the pre-transition brightness closer to the `B` goal brightness.

In the graph below,
the initial transitions are the nine traces starting around
the `A` brightness of 250.
Among those, the first AB transition is the rightmost pale-blue trace.
As the keypresses are timed to be 1/30 of the refresh interval apart,
the second pale-blue trace appears 1/3 of a millisecond
to the left of the first,
and the third 1/3 ms to the left of the second.

But once the sensor moves,
the starting brightness is much closer to the `B` goal line,
so reducing the real line's brightness
causes what the sensor sees to cross the goal more quickly.
The fourth pale-blue trace crosses the `B` goal line with a wider spacing
from the third
than there was between the earlier two pairs.
The fourth trace reads as lower latency as it started closer to the goal line.
The same can be seen between the fifth and fourth,
and the sixth and fifth.
Each of those shifts moves the reported latency earlier than it would have
been without the sensor movement.
The sixth moves the latency outside the range seen in tests without sensor
movement,
to 15 ms.
That 15-ms latency is artificially short because of the sensor movement.

Eventually, the sensor moved enough that the brightness was at or past
the `B` goal line before the key was pressed,
in the half millisecond captured before time zero.
Because that's before the keypress,
the tester knows that the brightness change wasn't caused by the keypress,
so those transitions are excluded from the latency histogram and statistics.
But the sensor movement means
that the reported latency statistics are based on fewer measurements.

Sensor movement can create latencies
much earlier than their normal range
if sensor noise keeps them short of the goal just long enough to
get past the 0 ms time.

This graph also illustrates why sampling is split into three subintervals.
The first three AB transitions (the first each of pale, medium, and dark blue)
roughly span the full monitor refresh window,
with the next six starting to fill in between them.
So when we drift away, as here, or, more typically, when some process starts up
and slows all our typing,
we already have a decent sampling of the original range of latencies.
If it were some added processing change, we would also get a decent
spread of the latency range while that extra process was running.
If some typing is randomly delayed, but others aren't,
we should get a decent spread of the latencies both with and without
the extra delay.
The brightness trace coloring by subinterval
helps to tease out which results belong in which set.

```{figure} /_static/examples/moved_sensor.png
---
width: 600px
align: center
name: fig-moved-sensor
class: dark-light
alt: >-
  The histogram has a
  6% bar at 15 milliseconds
  and a cluster of roughly equal height bars from 18 to 27.
  The latencies are labeled 15, 22, and 27
  for the minimum, median, and maximum.
  In the middle panel most of the traces no longer share a starting brightness.
  Nine start at the pretest A brightness.
  Then seven start out progressively lower, down to just above the goal.
  Finally, the remaining fourteen start below the goal.
  The B goal line is at 123.
---

As the sensor drifts off the typed area, each transition starts dimmer
and is measured as an artificially lower latency.
Transitions starting below the `B` goal line are excluded from
the latency histogram and statistics.
```

Sensor drift could also cause the expected `B` brightness to never be reached.
This could occur with a pattern that adds to the screen
if the sensor moves away from the typed area into an already blank area.
The sensor would see one blank area changed to another blank area,
and be blind to the typed change in the first blank area
it was no longer looking at.
The tester
still plots these and uses the max sampling time as their latency,
as the tester doesn't know if never reaching the goal is from
sensor movement or from a slow computer response.

Small sensor position vibration can be present,
as in all the traces of this figure,
without by itself significantly affecting the latency results,
as long as there is enough brightness separation between `A` and `B`.

(ex-pwm-dimming)=
## PWM dimming

For some monitors, dimming the overall brightness is done by
cycling the backlight power rapidly between fully on and fully off,
called [pulse width modulation (PWM)](https://en.wikipedia.org/wiki/Pulse-width_modulation).
Different ratios of on versus off vary the average brightness,
which is what the human eye perceives.
But the tester sees faster than the eye averages.
If the tester sees the backlight fully dark for too long,
it won't measure the latency,
as the pretest `A` and `B` brightness ranges expand downward and overlap.

If your display dims using just PWM, it's better to set it to full
brightness when using the latency tester.

LED backlights respond near-instantly to power changes,
so the brightness changes directly between fully on and fully dark.
With LED PWM below about 20 kHz,
the tester starts to see the fully dark phases.
The tester uses the average readings within each 50-microsecond subsample.
As the fully dark brightness reaches more readings in a subsample,
that subsample reads as dimmer.
The darkest such subsample sets the bottom of the range.
Eventually some subsample is dark enough that the
higher range overlaps the lower range
and the tester won't measure the latency.

(ex-pwm-dimming-example)=
### Examples

As a real example,
this is an older 60 Hz display
with its 180 Hz PWM CCFL backlight set to 80% brightness.
The PWM extends the ranges downward,
but they don't yet overlap because of the slow CCFL response.
To better show the PWM,
the brightness traces show the individual 50-microsecond subsamples,
while
the MAD values
and the left and right ends of the `B` goal line
remain at millisecond resolution.

```{figure} /_static/examples/pwm_80.png
---
width: 600px
align: center
name: fig-pwm-80
class: dark-light
alt: >-
  The histogram has just three bars
  at 45, 51, and 57 milliseconds.
  The brightness graph has three traces that begin by
  rapidly oscillating up and down between 450 and 800,
  with a period of 5.6 milliseconds.
  At around 40 milliseconds they start dropping one by one,
  pausing at an oscillating plateau around 230,
  where the B goal line sits.
  Then they settle to a lower oscillation range of around 70 to 140.
---

The PWM dimming lowers the average brightness of the traces
but widens the `A` and `B` brightness ranges.
With a slow-responding CCFL backlight,
the ranges are still separate,
so the test measures latency,
though shifted by the PWM.
```

With an LED backlight and slow PWM,
the tester sees overlapping `A` and `B` ranges.
This simulated trace
uses the 180 Hz PWM at 80% brightness as above
and the system parameters of the [monitor refresh](../01_intro/monitor_refresh.md)
simulations:
2 ms for the CPU to decide a response, 10 ms refresh period, and
roughly 6–10 ms for the display panel to settle.
The overlapping `A` and `B` ranges would cancel the test.

```{pikchr} 06_examples/pwm/pwm_led.pikchr
---
align: center
name: fig-pwm-led
alt: >-
  One trace that drops to dark every 5.6 milliseconds.
  The fully lit part of the trace
  steps from about 800 down to about 135 midway.
  The A and B range bars both reach down to 0.
  No goal line is drawn.
caption: >-
  With an LED backlight, PWM drops the brightness all the way to zero.
  With 180 Hz PWM, the pretest `A` and `B` ranges overlap and
  the tester won't measure the latency.
---
```
