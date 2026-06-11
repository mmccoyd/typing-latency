# Examples

Here are a few example graphs showing
clean results,
a busier machine,
sensor movement,
and tangled brightness effects.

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
As USB requires an accurate clock, that suggests that the microcontroller's
clock rate is accurate.

## Busier machine

Changing to the `backspace3` pattern, but leaving everything else the same,
concentrates a little more work for the computer
at the time when it's trying to display the typing.
A few of the `AB` transitions are still in the original
28–38 ms range,
but most have moved 10 ms later, and several have moved 20 ms late.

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

```{image} /_static/examples/moved_sensor.png
:width: 600px
:align: center
:class: dark-light
:alt: Graph result showing starting brightness shifting toward and past B goal line.
```

Alternatively, when using a pattern that adds to the screen,
sensor movement away from the typed area will cause the change
to eventually never be seen,
returning a latency at the maximum delay the tester checks at.

Smaller bits of movement that oscillate around the established spot,
from holding the sensor mostly but not fully steady,
will show up as noise.
As long as there is enough brightness separation between `A` and `B`,
they won't significantly affect the latency results.

If you get very low or very high latency, check the graph view for sanity.
Bogus results are fairly obvious,
but our list of future improvements includes
aborting a test if returning to A doesn't restore its expected brightness.




## Longer tangled pattern

Patterns that type several keys have more going on,
which can show up in the brightness graph.
A simple change is that the spot under the sensor might be further
into the typed sequence, so the 
main change the sensor sees may be typed two to four milliseconds later.
The computer is also doing more, so updates may be delayed,
as in the busier machine example.

But a more tangled brightness graph can result from the cursor
and typed changes both passing under the sensor,
based the sensor location in the line and
on update decisions by the editor and the computer system.

```{image} /_static/examples/multi_bright_steps.png
:width: 600px
:align: center
:class: dark-light
:alt: Graph result showing multiple brightness steps in going from starting to final brightness. Some getting brighter before getting darker.
```






