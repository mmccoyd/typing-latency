# How measurements are taken

The tester measures
how long it takes after typing
for the physical screen _brightness_ to change,
using a light _sensor_ over the expected change area.
From
the brightness expected from
the starting text and cursor location, `A`,
to
the new text and cursor location, `B`.
An example of going from `A` to `B` would be typing
Backspace
to remove the `#`
in `#▏` to get to `▏`.
That [pattern](../04_use/patterns.md), `backspace1`, is used below.

The tester reports latencies in milliseconds,
as a meaningful resolution when discussing typing latency.
Much coarser misses nuance, and finer doesn't match the scale of typical values.
For simplicity,
the description here skips some monitor refresh-interval setup steps
covered on the [next page](monitor_refresh.md).

The typed changes are intended to remain on one screen line,
and, for safety, the tester never types Enter or Tab.
But for illustration,
it helps to lay out multiple copies of that line
to show how the line changes throughout the test.
This shows the within-line alignments between the `A` text,
the `B` text,
and the sensor location.
Below,
the line with `A` shows `#` at the sensor location
and the text cursor `▏` next to it.
The test removes the `#` to reach `B`,
which shows just the cursor `▏` at the sensor location.

```text
In your editor or text field.
Sensor sees | Commentary on the screen state ...

   #▏         text A: '#' and cursor '▏', time 0.
   ▏           "   B: ''   "    "    '▏', time later.  - After typing Backspace
   ↑
   Sensor location                                     - Hopefully not moving
```

Going from `A` to `B` by removing text is less intuitive than adding it,
but typing might add or remove text.

The separate views of `A` and `B` below may help,
and there are more examples of A-to-B patterns
in <project:../04_use/patterns.md>.

## Test preparation

The tester needs to know what brightness to expect from `A` and `B` during the
latency timing.
These are the _prior_ `A` and `B` _ranges_.
For each of `A` and `B`, the tester types what's needed to get it on screen,
waits long enough to be sure the change has appeared,
and then measures 20 milliseconds of brightness at the sensor.

Measuring at `A`, such as with pattern text of `#`.

```text
In your editor or text field.

text.  #▏
       ↑
       Sensor location
```

And separately at `B`, such as after typing Backspace to remove the `#`.

```text
In your editor or text field.

text.  ▏
       ↑
       Sensor location
```

These prior `A` and `B` ranges are shown
on the brightness vs. time graph
as vertical bars along the brightness axis,
with the measurements shown as short runs of brightness values,
as seen in the graph below.
If the ranges can't be measured,
the test is stopped.

The tester sets a brightness goal for the
`A` to `B` transition
that's
two-thirds of the way between
the edges of the `A` and `B` ranges,
the _`B` goal_ line.
The detail graph shows the `B` goal line where the AB traces cross it.
If the analog-to-digital converter (ADC)
didn't measure enough separation between the ranges,
at least 12 ADC counts,
the test is stopped.

The tester is always recording the sensor brightness, every 2 microseconds.
The ADC readings
are moved by direct memory access (DMA) hardware
to a large buffer that keeps the most recent 16 milliseconds,
without loading down the microcontroller's CPU.

(how-measure-latency-timing)=
## Latency timing

To measure the `A` to `B` latency, the tester first
returns the screen text to `A`,
waits a bit,
and then _types_ to create `B`.

The time of the first keypress for each A to B transition
is scheduled so that collectively the first keypresses
span the width of the monitor refresh interval.
For example, typing `###` involves three presses and three releases,
while typing `#` involves one press and one release.
The moment when the first press is queued is planned.
The releases and any remaining presses are queued as soon as the
USB hardware is ready again.

The tester measures latency from just before
it _queues the key press_ for `B`'s first key,
with a microsecond timestamp taken on the microcontroller's clock.

The raw sensor readings are summarized into
50-microsecond-wide subsamples by condensing
batches of 25 readings into a mean brightness,
after removing the 5 lowest and the 5 highest readings from the batch.

To satisfy the `B` goal line,
the mean for each subsample must stay
at or past the `B` goal line
for ten milliseconds.
The `B` goal line crossing time is found by interpolating
between the means of the first satisfying subsample and the subsample
before that.

Once the `B` goal line is satisfied,
about 20 milliseconds of readings are taken
to capture the brightness tail.
Then the tester types to return to the `A` text
and gives it some time to settle.

Each millisecond of the
AB transition is summarized
as a sample
that's the mean of the subsample brightness means
from 0.5 milliseconds before to 0.5 milliseconds after.

The latency is the millisecond nearest to the
`B` goal line crossing time,
the millisecond whose sampling time window
includes the goal line crossing.
The raw readings' median and
[median absolute deviation](https://en.wikipedia.org/wiki/Median_absolute_deviation)
(MAD) are also reported for each millisecond.
The interpolated sub-millisecond `B` goal line crossing time is reported.
The detail graph shows the per-millisecond brightness mean and MAD
as a transition trace.

## Test reporting

After each AB transition,
the microcontroller sends a detailed report over the USB serial port,
timed to not interfere with the latency measurement.

### Graphed report

An optional detailed graph can be created from the USB serial data.
The graph utility also logs the USB serial data to disk.

```{include} _graph_structure.md
```

```{figure} /_static/demo_simple/test_2.png
---
width: 600px
align: center
name: fig-graphed-report
class: dark-light
alt: >-
  The histogram is labeled 24, 33, and 51 milliseconds for the minimum,
  median, and maximum. Most brightness traces fall between about 25 and 40
  milliseconds, with a few falling late near 45 to 50.
  The bottom, third, panel
  "USB queue and acknowledge of the press of
  each first key", shows the press times spread evenly across the
  assumed monitor refresh interval, the ack times soon after
  each press time.
---

The graphed report for a 30-transition test.
The latencies shown match the typed summary below.
```

### Typed report

After finishing the desired number of transitions,
the microcontroller creates a _typed summary_ on the screen line
with the minimum, median, and maximum latencies.
The typed summary includes a latency histogram with 10-millisecond-wide bins,
using `9` for many in a bin, `1` for few, and `_` for almost none.

```{literalinclude} /_static/demo_simple/editor_t2_post.txt
:language: text
:start-at: In
```

The filtering and reporting of latencies are the same as for the
graphical report.
Transitions that never satisfy the `B` goal line
use the max sampling time as their latency.
Transitions at or past the goal before the press are excluded.
If every transition is excluded,
the latencies are shown as `---` and the histogram is blank.

The optional detailed graph helps with a human check that
the summary report doesn't include bad readings.
Such bad readings can happen from either sensor movement or noise.

