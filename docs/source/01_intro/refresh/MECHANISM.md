# Mechanism overview for the refresh sketches

What these should have.

## General frame

-   Title
    -   "Brightness vs. time after device queues first key press"
    -   Top left
    -   Starting a bit left of the axis, as the real one does
-   Axis
    -   Brightness (left)
        -   Unlabeled, like the real graph
        -   One value label at the top for scale, for example, 950
        -   Zero value label
        -   Dimmer than the bottom axis, as only relative brightness matters
    -   Time (bottom)
        -   Label below it "Milliseconds" like the real one
        -   Tick marks and labels every 10 milliseconds for scale
        -   Zero value tick and label
        -   A consistent bottom range across graphs so that changes in the
            transition slope stand out.
        -   Max value at 25, to make adjacent traces more distinguishable
        -   Vertical grid lines every 5 ms, brighter at the tens,
            as a time reference beside each trace.
-   Color
    -   Background: Gray, for dark or light mode viewing
    -   Foreground: off-white, so not too harsh
    -   Match the real graph colors
-   Pre `A` and `B` ranges
    -   Pre `A` and `B` bright ranges are picked for the graph
    -   Plotted as just vertical green bars just left of the axis
-   Goal line
    -   Drawn at bright 2/3 of way between the inner edges of pre `A` and `B`
    -   Span: the full x-axis for visual simplicity.
    -   Color: Green

## Brightness traces

-   Pale, medium, and dark blue
-   Six of each color. Just enough to show clumping or outliers.
-   Shape
    -   The onset curve starts after the CPU delay.
    -   Fast onset of change (small radius)
    -   Middle flat transition region
    -   Slower settle to final value (larger radius).
        Onset of the settle should be early enough that
        the goal line is at risk of landing in the less steep and sharp
        part of the settle.
-   `B` crossing time isn't a directly configurable parameter
    in the graph creating code and doesn't need to be.
    The user doc strives for saying 'roughly' for this reason
    and for simplicity.

## Trace order

Trace color is the subinterval the press targeted, counted from
the refresh start: pale for the first, medium for the second, dark
for the third.

A press early in the refresh waits longest for the next refresh to
show it, so within one refresh interval of onsets the bands run dark,
medium, pale from left to right.
A band that drifts past the refresh start wraps to the other end of
that interval, so one color can appear at both ends.

### Spatial order on the x-axis

The progression and the wrap seem easiest to understand visually
if dark blue is what wraps.
So the subinterval 0 traces lay down together,
each to the left of the one before it.
Then the subinterval 1 traces all sit to their left.
Then the subinterval 2 traces are split,
with the first group of them left of the 1 traces,
and the second group is wrapped around to longer traces
than the starting 0 traces.

### Trace z order

The user document talks about when various presses occur in time.
This is related to the latency because of the subinterval planning,
but different from latency.
Traces occur in time as ordered below.
They should be drawn in a z-order that reflects that,
just like Altair does for the real graph.

```text
Pass, subinterval
0, 0, ab message ID=0, bottom z, pressed first
0, 1, ab message ID=1
0, 2
1, 0
1, 1
1, 2
... through pass 4
5, 0
5, 1
5, 2, ab message ID=17, top z, pressed last
```

This doesn't mean dark blue is always over medium or pale,
but rather that later (pass, subinterval) pairs are always over
earlier ones.

