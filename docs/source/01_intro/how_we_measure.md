# How measurements are taken

The tester measures
the time it takes after typing
for the physical screen _brightness_ to change
from (A) the brightness expected from
the starting cursor location and _text A_
to
(B) a new cursor location and text _B_,
using a light _sensor_ over the expected change area.
An example would be using backspace to delete the '#'
in A: '#▏' to get to B: '▏'.

The changes are made on one screen line,
but the side to side alignment between the A and B
versions and the sensor location
might be illustrated by the lines below,
where A has '#' which is deleted to get to B.

```text
In your editor or text field.

   #▁   text A '#' and cursor ▁, time 0.
   ▁     "   B ''   "    "    ▁, time later.  - After typing backspace.
   ↑
   Sensor location                            - Hopefully not moving.
```

Deleting text is less intuitive from A to B than adding it,
but it has explanation advantages later.
Certainly typing might add or delete text.

The separate views of A and B below may help,
and there are more examples of A-to-B patterns
in <project:../04_use/patterns.md>.

## Test preparation

The tester needs to know what brightnesses to expect from A and B during the
latency timing.
These are the _prior_ A and B _ranges_.
For each of A and B, it types what is needed to get it on screen,
waits long enough to be sure the change has appeared on screen,
and then measures a few milliseconds of brightness at the sensor.

Measuring at A, such as with pattern text of '#'.

```text
In your editor or text field.

text.  #▁
       ↑
       Sensor location
```

And separately at B, such as after typing backspace to remove the '#'.

```text
In your editor or text field.

text.  ▁
       ↑
       Sensor location
```

The detail graph, below, shows these prior A and B
brightness samples and ranges on the left.

## Latency timing

To measure the A to B latency, the tester first
returns the screen text to A,
waits a bit,
and then _types_ to create B.
The clock starts with the start of the initial HID _key press queuing_
within the microcontroller.

The brightness is over sampled with nine samples per millisecond,
each 50 microseconds apart over the first part of the millisecond,
with the tester reporting the median and the median absolute deviation
(MAD) of those nine.
The detail graph shows the per-millisecond brightness and MAD
for each _AB transition trace_.

The tester considers that B has appeared on screen when the brightness
reaches two thirds of the way between
the A and B range edges.
This is the _B goal_ line.
The brightness must stay at or past that value for ten milliseconds.
The detail graph shows the B goal line where the AB traces cross it.

Once the B brightness goal line is reached, a few more samples are taken
to capture the B brightness tail.
Then the tester types to return to the A text and gives it some time to settle.
The summary graph shows each AB latency with labels for the minimum, median,
and maximum latency.

The first key press of each AB transition is timed so that together
they span the width of the configured monitor refresh interval.
The queue and acknowledgment times within that interval are
shown in the lowest graph.

```{image} /_static/demo_simple/latest.png
:width: 600px
:align: center
:class: dark-light
:alt: Two graphs: The top, titled "Typing latency", plots the millisecond latency of each A to B transition. The bottom, titled "Brightness vs time after typing", plots each of those transitions by millisecond. Machine and test details are shown below the bottom graph. The latencies shown match the quick typed results above.
```



## Test reporting

After each AB transition,
the microcontroller sends a detailed report over the USB serial port,
timed to avoid overlapping with the latency measurement.

After finishing the desired number of transitions,
the microcontroller creates a _typed summary_ on the screen line
with the minimum, median, and maximum latencies,
and a latency histogram with ten millisecond wide bins,
using 9 for many in a bin, 1 few, and _ almost none.

```{literalinclude} /_static/demo_simple/editor_5_post.txt
:language: text
:start-at: In
```
 
The optional detailed graph created from the serial data
helps with a human check that
the summary report doesn't include bad readings.
Those can happen from either sensor movement or noise.
The graphing utility also logs the serial port data to disk.

## Tester controls

The main microcontroller button starts a test;
the second cycles through various _AB pattern_ choices
—useful for different cursor, brightness, or font sizes;
while the third cycles through assumed monitor refresh rates.

## Hardware

For hardware, we've used
the HW5P-1 photo-transistor with a 2 μs rise and fall time,
a light shield made from heat shrink tubing,
a 47 kΩ resistor,
and the Pimoroni Tiny 2350 or 2040 with C++ firmware for the tester.
This is the hardware of the example no-solder setup.

