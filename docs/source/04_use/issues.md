# Issues

Brightness separation and sensor movement are the two likeliest issues
when trying to measure the latency.

(issue-ab-separation)=
## Not enough `AB` brightness separation

If the microcontroller can't distinguish between the initial brightness
of parts `A` and `B`, it types a diagnostic and cancels the test.

```{literalinclude} /_static/demo_simple/editor_4_not_enough.txt
:class: editor-block
:language: text
```

Here the `A` range is brighter `[30 40]`,
but separated by only ten from the `B` range `[10 20]`.

### Blinking cursor

A blinking cursor is the most likely cause.

Solution: See [Cursor blinking off](cursor.md).

### Mechanical

-   The sensor wires aren't firmly seated,
    which can easily happen where the sensor connects to the jumper wires.
    If the ranges reported are identical, such as `[15 15] [15 15]`,
    this is very likely the case.

    Solution: Reseat the wires.

-   The sensor isn't positioned over the part of the screen that's changing.
    One likely cause is that your input cursor is in a different window than the
    one the sensor is watching.
    Or the sensor and cursor could be on different lines, within the same window.

    Solution: Refocus the intended window
    or reposition the cursor within it.

### Alignment

The sensor is near the change but not sufficiently centered on it.

-   Solution: Larger font, 50% larger than the sensor's field,
    to make the change affect a larger area,
    making it easier to align the sensor on it.
    Though a large font isn't usually needed long term.
-   Solution: A larger pattern.
    The `hash3` pattern changes a large area on the line,
    leaving vertical alignment the main concern.
    But it usually reports longer latencies than the real ones,
    depending on where the sensor lands within it.
    See the [multi-key patterns](#ex-multi-key-patterns) example.

### Too subtle

-   A color scheme with muted shades can be nice for the eyes
    but is less obvious to the sensor.

    Solution:
    A black and white terminal is the place to start if facing issues,
    but it isn't usually needed long term.

-   A bright room has a similar effect, decreasing the screen's change in
    relative terms.

    Solution:
    The sensor's light shield helps with this,
    as does a block [cursor](cursor.md) with the
    `space1` or `space3` [pattern](patterns.md).

## Sensor position movement

For clean and accurate results, you want the sensor position to not move much
relative to where the typing is happening on screen.
Sensor movement comes in two forms: vibration and drift.

Solution:
Rigging a simple mechanical brace to hold the sensor helps with both.
It's very handy for repeated tests, but not needed for quick ones.
Try to anchor the brace to the screen, not just the desk,
to limit the range of movement possible between sensor and screen.

Solution:
Anchor your hand to the screen edge,
if you're holding the sensor by hand.

### Vibration

Vibration is the sensor position moving back and forth,
but staying near its start-of-test position.
It shows up in the graph as brightness noise,
moving brightness lines up or down.
It mostly affects how clean the plot looks, not the latency results.
As long as vibration doesn't change the brightness by more than about a third
of the `AB` brightness separation, some vibration is fine.

Solution: A little is fine, or bracing reduces it.

### Drift

Sensor drift is the sensor position moving far from its start-of-test position.
It's normally in one direction, but large vibration has a similar effect.
Drift can change the reported latencies,
as described in the [sensor drift](#ex-sensor-drift) example.
The tester is timing until the current brightness reaches the `B` brightness
measured at the start of the test.
Moving too far from where it recorded the start-of-test `B` value
invalidates the latency results.

Solution:

-   A larger font to make a given movement matter less in terms
    of the area of change.
-   Not adjusting the sensor to be "better" aligned during the test.
-   If using a mechanical brace,
    put a little sensor wire tension toward the screen.
    But you should also let the brace and sensor wire work out any
    residual sideways position tension before the test, not during it.
    Tapping the screen edge can separate the screen from the sensor briefly,
    allowing the screen and sensor to meet back up at a spot
    where the sensor will stay.
