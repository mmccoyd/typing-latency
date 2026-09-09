# Issues

Brightness separation and sensor movement are the two likeliest issues
when trying to measure the latency.

(issue-ab-separation)=
## Not enough `AB` brightness separation

If the microcontroller can't distinguish between the initial brightness
of parts `A` and `B`, it prints a diagnostic and cancels the test.

```{literalinclude} /_static/demo_simple/editor_4_not_enough.txt
:class: editor-block
:language: text
```

Here the `A` range is brighter `[15 20]`,
but separated by only two from the `B` range `[10 13]`.

### Blinking

A blinking cursor is the most likely cause.
To turn that off, see [Cursor blinking off](cursor.md).

### Mechanical

-   The sensor wires aren't firmly seated,
    which can easily happen where the sensor connects to the jumper wires.
    If the ranges reported are identical, such as `[15 15] [15 15]`,
    this is very likely the case.
    The solution is to reseat the wires.
-   The sensor isn't positioned over the part of the screen that's changing.
    One likely cause is that your input cursor is in a different window than the
    one the sensor is watching.
    Or the sensor and cursor could be on different lines, within the same window.
    The solution is to refocus the intended window
    or reposition the cursor within it.

### Alignment

The sensor is near the change but not sufficiently centered on it.

-   One solution is a font 50% larger than the sensor's field,
    to make the change affect a larger area,
    making it easier to align the sensor on it.
    Though a large font isn't usually needed long term.
-   Another solution is a larger pattern.
    The `hash3` pattern changes a large area on the line,
    leaving vertical alignment the main concern.
    But it can report longer latencies than the real ones,
    depending on where the sensor lands within it,
    see the [multi-key patterns](#ex-multi-key-patterns) example.

### Too subtle

-   A color scheme with muted shades may be nice for the eyes
    but is less obvious to the sensor.
    A black and white terminal is the place to start if facing issues,
    but it isn't usually needed long term.
-   A bright room has a similar effect, decreasing the screen's change in
    relative terms.
    The sensor's light shield helps with this,
    as does a block cursor with the `space1` or `space3` patterns.
    See the [patterns](patterns.md) page.

## Sensor movement

The tester is timing until the brightness reaches a level it
measured in the test setup.
Moving the sensor can throw that off,
as described in the [sensor movement](#ex-sensor-movement) example.

Solutions to this are:

-   A larger font to make a given movement matter less in terms
    of the area of change.
-   A steadier hand holding the sensor,
    or bracing the hand on the screen edge.
-   Not "adjusting" the sensor to be better aligned during the test.
-   Using some mechanical clamp to hold the sensor and take the human
    out of that part of the loop.
    This is very handy for repeated tests,
    but not needed for quick ones.
