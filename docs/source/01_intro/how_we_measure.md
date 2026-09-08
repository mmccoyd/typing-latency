# How measurements are taken

The tester measures
how long it takes after typing
for the physical screen _brightness_ to change,
using a light _sensor_ over the expected change area.
From
(A) the brightness expected from
the starting cursor location and text
to
(B) the new text and cursor location.
An example of going from `A` to `B` would be using backspace to remove the '#'
in '#▏' to get to '▏'.
The tester reports latencies in milliseconds,
as a meaningful resolution when discussing typing latency.
Much coarser misses nuance, and finer doesn't match the scale of typical values.

The changes are intended to remain on one screen line,
and, for safety, the tester never types enter or tab.
But for illustration,
it helps to lay out multiple copies of that line
to show how the line changes throughout the test.
This shows the side to side alignment between the `A` text,
the `B` text,
and the sensor location.
Below,
the line with `A` shows '#' at the sensor location
and the text cursor '▏' next to it.
The test removes the '#' to reach `B`,
which shows just the cursor '▏' at the sensor location.

```text
In your editor or text field.
Change | Commentary on the change...

   #▏   text A '#' and cursor ▏, time 0.
   ▏     "   B ''   "    "    ▏, time later.  - After typing backspace.
   ↑
   Sensor location                            - Hopefully not moving.
```

Removing text is less intuitive than adding it from `A` to `B`,
but typing might add or remove text.

The separate views of `A` and `B` below may help,
and there are more examples of A-to-B patterns
in <project:../04_use/patterns.md>.

## Test preparation

The tester needs to know what brightness to expect from `A` and `B` during the
latency timing.
These are the _prior_ `A` and `B` _ranges_.
For each of `A` and `B`, it types what's needed to get it on screen,
waits long enough to be sure the change has appeared,
and then measures a few milliseconds of brightness at the sensor.

Measuring at `A`, such as with pattern text of '#'.

```text
In your editor or text field.

text.  #▏
       ↑
       Sensor location
```

And separately at `B`, such as after typing backspace to remove the '#'.

```text
In your editor or text field.

text.  ▏
       ↑
       Sensor location
```

These prior `A` and `B` ranges are shown
on the brightness vs. time graph
as vertical bars along the brightness axis,
with the measurements shown as short runs of brightness values.


## Latency timing

To measure the `A` to `B` latency, the tester first
returns the screen text to `A`,
waits a bit,
and then _types_ to create `B`.
The latency clock for `B` begins with the start of its initial
HID _key press queuing_ within the microcontroller.

The brightness is oversampled with nine samples per millisecond,
50 microseconds apart over the first part of the millisecond,
with the tester reporting the median and the
[median absolute deviation](https://en.wikipedia.org/wiki/Median_absolute_deviation)
(MAD) of those nine samples.
The detail graph shows the per-millisecond brightness and MAD
for each _AB transition trace_.

The tester sets a brightness goal for the
`A` to `B` transition
that's
two-thirds of the way between
the edges of the `A` and `B` ranges.
This is the _`B` goal_ line.
The brightness must stay at or past that value for ten milliseconds,
so for one initial measurement plus ten more spaced a millisecond apart.
The detail graph shows the `B` goal line where the AB traces cross it.

Once the `B` brightness goal line is satisfied, a few extra samples are taken
to capture the `B` brightness tail.
Then the tester types to return to the `A` text and gives it some time to settle.

The first keypress of each AB transition is planned so that together
those first keypresses span the width of the configured monitor refresh
interval.
For example, typing `###` involves three presses and three releases,
while typing `#` involves one press and one release.
The moment when the first press is queued is planned.
The releases and any remaining presses are queued as soon as the
USB hardware is ready again.

## Test reporting

After each AB transition,
the microcontroller sends a detailed report over the USB serial port,
timed to not interfere with the latency measurement.

### Graphed report

An optional detailed graph can be created from the serial data.
The graphing utility also logs the serial port data to disk.

-   The top summary shows each AB latency with labels for the minimum,
    median, and maximum latency.
-   The middle plots
    the pretest `A` and `B` brightness values and ranges,
    the brightness and median absolute deviation
    of each AB transition vs. time, and
    the `B` goal line.
-   The bottom shows the queue and acknowledgment times of the
    first keypresses within the refresh interval.
    The press times are colored in three shades of blue that match
    corresponding brightness lines in the middle graph.

```{image} /_static/demo_simple/test_2.png
:width: 600px
:align: center
:class: dark-light
:alt: Two graphs: The top, titled "Typing latency", plots the millisecond latency of each `A` to `B` transition. The bottom, titled "Brightness vs time after device queues keypress", plots the brightness vs. millisecond of each of those transitions. Machine and test details are shown below the bottom graph. The latencies shown match the quick typed results below.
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

<!-- vale Google.WordList["above"] = NO -->

The optional detailed graph helps with a human check that
the summary report doesn't include bad readings.
Such bad readings can happen from either sensor movement or noise.

