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

Most laptop screens have a 60 Hz refresh interval as seen in the
[basic use](../04_use/basic) walkthrough.
But a 100 Hz refresh interval lets us illustrate two things.

```{figure} /_static/examples/tidy.png
---
width: 600px
align: center
name: fig-tidy
class: dark-light
alt: >-
  Latencies form one tight cluster, labeled 21, 25, and 31 milliseconds
  for the minimum, median, and maximum. The brightness traces fall
  together between about 21 and 31 milliseconds. In the bottom panel the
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
With a 60 Hz monitor, the monitor refresh interval is 16.67 ms,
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
For example,
the last medium-blue sample is near the end of the run,
while the first deep-blue sample, its neighbor to the right,
is near the very start of the test run.
This is because each subinterval is filled in from earlier to later, left to right.

If such neighbors plot in the same area of the queue
and acknowledgment graph,
the difference between those `ack` times is the total clock drift
between the USB and microcontroller clocks over that period.
So that provides an easy slight underestimate of the clock drift
over the full test run.
Here, seen around 7 ms, that drift's around 0.2 ms,
not enough to affect the latency result validity.

## Latency tail

Expanded input processing, such as checking spelling or grammar,
or other machine activity
can stretch out the latency distribution.
This is more realistic than the carefully tidy one above,
but its extent depends on the system stack and tools being used.

Here we show a modest latency expansion from
a normal editor configuration editing a Markdown file,
specifically `nvim scratch.md`.
Repeatedly making the same `backspace1` change to a line (`foo#▏` → `foo▏`)
doesn't vary the conditions the way typing a variety of characters would.
But the expanded software stack still drags out the latency distribution,
not just moves its center.

```{figure} /_static/examples/tail_from_markdown.png
---
width: 600px
align: center
name: fig-tail
class: dark-light
alt: >-
  The histogram peaks near 29 milliseconds, labeled 21, 29, and 47 for the
  minimum, median, and maximum, with a thin tail of bars past 40. Most
  brightness traces fall between about 21 and 37 milliseconds, with two
  stragglers falling near 44 and 47.
---

With a full editor configuration editing a Markdown file,
most latencies still bunch between 21 and 31 ms,
but a latency tail stretches to 47 ms.
```

(ex-multi-key-patterns)=
## Multi-key patterns

Using a multi-key pattern,
such as `backspace3` `"###▏" -> "▏"`,
adds a latency artifact from the pattern setup, not the system.
Multi-key patterns will give results with a less careful sensor
placement,
but those results likely don't measure where the first change appeared,
the first key's latency.
The default multi-key patterns cover a wider typed area,
with the change starting at the beginning or the end.
So if the sensor is placed at the center of the pattern,
the change takes longer to reach the sensor.
That adds some initial delay.

The update window here is still 10 ms wide, yet the latencies span 23 ms.
One update got lucky,
appearing early and at the end of the normal latency range.
From the brightness values,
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
  The histogram has one isolated bar at 29 milliseconds and a cluster from
  about 44 to 52, labeled 29, 47, and 52 for the minimum, median, and
  maximum. In the middle panel the brightness first rises from about 33 to
  41 before falling to about 12, except for one trace that falls straight
  down without rising.
---

The `backspace3` pattern first brightens the sensor area before darkening it,
putting most of the measured latencies between 44 and 52 ms.
One transition skipped the rise and reports a truer 29 ms,
near the slow end of the single-key latencies of {numref}`Fig. %s <fig-tidy>`.
```

(ex-sensor-drift)=
## Sensor position drift

The tester assumes that the sensor's physical position doesn't move very far
during the test.
If the sensor moves too far from where the start-of-test `A` and `B`
brightness ranges were measured,
the precalculated `B` goal line will be reached earlier, later, or never.
For this example,
we let the tester create its AB baseline
and measure several AB transitions.
Then we slowly moved the sensor
toward the empty line above where the tester was typing.

At first, that just reports slightly faster latencies,
as the AB change is starting much closer to the final brightness value.
But eventually, the measured brightness starts past the `B` goal brightness.
So as soon as the tester looks at the brightness values,
it decides the typing reached the screen,
which is wrong; the sensor is no longer looking where the tester is typing.

This graph also illustrates why sampling is split into three subintervals.
The first few tests roughly span the full monitor refresh window,
with additional tests filling in between them.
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
  The histogram has an isolated bar at 2 milliseconds and a cluster from
  about 20 to 30, labeled 2, 23, and 29 for the minimum, median, and
  maximum. In the middle panel the traces no longer share a starting
  brightness: successive ones begin lower, from about 27 down toward the B
  goal line at 15, and the lowest start near 10, already below it.
---

As the sensor drifts off the typed area, each transition starts dimmer.
For any transition starting below the `B` goal line,
the tester counts the change as already seen and reports a false 2 ms.
```

Sensor drift could also cause the expected `B` brightness to never be seen.
This occurs with a pattern that adds to the screen
if the sensor moves away from the typed area,
making the sensor blind to the typed change.
The latency returned would be the maximum delay the tester checks at.

Small sensor vibration that oscillates around the measured start-of-test spot,
from holding the sensor mostly but not fully steady,
will show up as brightness noise.
As long as there is enough brightness separation between `A` and `B`,
such vibration won't significantly affect the latency results.

If you get very low or very high latency, check the graph view for sanity.
Bogus results are fairly obvious,
but our list of future improvements includes
aborting a test if returning to `A` doesn't restore its expected brightness.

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

### Examples

As a real example,
this is an older 60 Hz display
with its 180 Hz PWM CCFL backlight set to 80% brightness.
The PWM extends the ranges downward,
but they don't yet overlap because of the slow CCFL response.
To better show the PWM,
the brightness traces show the individual 50-microsecond subsamples,
while
the `B` goal line's ends
and the MAD values
remain at millisecond resolution.

```{figure} /_static/examples/pwm_80.png
---
width: 600px
align: center
name: fig-pwm-80
class: dark-light
alt: >-
  The histogram has just three bars at 45, 51, and 57 milliseconds.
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
uses the 180 Hz PWM set to 80% brightness as above
and the system parameters of the [monitor refresh](../01_intro/monitor_refresh.md)
simulations:
2 ms for the CPU to decide a response, 10 ms refresh period, and
roughly 6–10 ms for the display panel to settle.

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
