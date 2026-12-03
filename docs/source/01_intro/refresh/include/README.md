# Shared chunks for the refresh sketches

The three chunks every sketch includes, in this order,
the model chunks the synced examples add after them,
what each one defines for the sketch,
and the Pikchr behaviors the sketches lean on.
The sketches themselves, and what they show, are described in the
`README.md` one folder up.

## Chunks

Include order matters, as Pikchr reads top to bottom and the docs'
`pikchr_directive` extension splices each chunk in where its
`#include` line sits.

-   `colors.pikchr`: colors matched to the report graph's Altair dark
    theme. Background `clr_bg`, foreground `clr_fg`, the grid grays
    `clr_grid` and `clr_grid_dim`, goal green
    `clr_goal`, and the three trace blues `clr_trace_light`,
    `clr_trace_mid`, `clr_trace_dark`, which are the blues scheme at
    0.1, 0.45, and 0.8, as the report clips it.
-   `frame.pikchr`: the chart frame. Defines `Frame`, the plot area, and
    the variables traces plot against: `frame_x0`, `frame_y0` for the
    southwest corner at time 0 and dark, `frame_ms` in inches per
    millisecond, and `frame_h` as the plot height. The plot is 25 ms
    wide: with the 2 ms CPU the traces settle by about 20 ms, and the
    narrow span gives their steps room. Vertical grid lines every
    5 ms, brighter at the tens, give each trace a time reference
    beside it, so that traces at the same time in two sketches can be
    seen to match. Its background box also bounds the margin trim, see below.
-   `traces.pikchr`: the macros. Expects the sketch to set the pre `A`
    and `B` ranges by edge role, `lvl_a_in`, `lvl_a_out`, `lvl_b_in`,
    `lvl_b_out`, where the inner edge faces the other range, plus
    `lvl_a` and `lvl_b` for where traces sit, usually the midpoints.
    Naming edges by role keeps the goal line right whether the traces
    run dark to bright or bright to dark.
    -   `trace(onset_ms, settle_ms, from, to, color)`: one trace, flat
        at `from` until onset, then a straight change that would reach
        `to` at settle. The settle corner's radius rounds that into the
        flat, so the trace visibly settles a little after `settle_ms`.
        Where it crosses the goal line falls out of the shape, so a
        sketch picks `settle_ms` to get the crossing it wants.
    -   `ranges()`: the two range bars left of the axis.
    -   `goal(from_ms, to_ms)`: the goal line, two thirds of the way
        from the `A` inner edge to the `B` inner edge.

-   `sync_model.pikchr`: the shared setup for the examples that sync
    the refresh start, the `hz_once_*.pikchr` and `adaptive_*.pikchr`
    sketches. Sets the levels, the 2 ms CPU and 10 ms refresh model,
    the sync's first-press placement, and `real_refresh(hz)`, which the
    example calls before its press calls with the real refresh rate the
    user page quotes for it. That sets the drift per press, `drift_ms`,
    positive for a real period longer than the user's Hz gives, from
    the 49 refreshes the tester takes between presses.
    The two model chunks below include it, so a sketch includes one of
    them after `traces.pikchr`, not this chunk itself. Each defines a
    `press(pass, sub, wrap, color)` macro that places one trace by its
    schedule plus its lag. Sketches call it in press order, one pass at
    a time, so each trace draws over the ones pressed before it.
    -   `hz_once_model.pikchr`: the static model, for the "Static model"
        section. The lag is the drift accumulated over every press
        since the sync.
    -   `adaptive_model.pikchr`: the adaptive model, for the "Adaptive
        model" section. The start resyncs each pass end, so the lag
        is two, three, and four drifts for a pass's three presses,
        until `adopt_pass`, the first pass on the fit, from which it's
        none. The sketch sets `adopt_pass`: 3 for a first test, as the
        fit needs the sync pass and three timed passes, 0 for a test
        starting from an earlier fit, and 6, past the last pass, for a
        test that never adopts.

Levels are fractions of the plot height, 0 dark to 1 bright.
Times are milliseconds on the frame's axis.

## Pikchr behaviors the chunks rely on

-   **Macros paste arguments as text.** `define name { ... }` with
    `$1` to `$9`, invoked `name(a, b)`. An argument such as
    `onset + len` pasted into `$2 * frame_ms` multiplies first, so the
    macros write `($2)`. A color variable passes as an argument.
-   **`rad` on a line rounds every corner.** A trace needs a sharp
    onset and a gradual settle, so it's two lines meeting on the slope,
    each with its own radius. The join is seamless as long as the slope
    beyond the join is longer than that corner's radius; `tr_join` in
    `traces.pikchr` sets where the join sits.
-   **One `with .X at` per object.** A second one fails with "location
    fixed by prior at". Size a box with `width` and `height` instead.
-   **The extension trims margins by path coordinates and text
    anchors,** not text widths, so a label at the edge gets clipped.
    Any object that emits a path bounds the trim. The frame's filled
    background box does that; a `box color none` draws nothing but also
    works, while `box invisible` emits nothing.

## Previewing a sketch

Render with the extension's standalone mode, which expands the
includes, then view the SVG:

```bash
python3 docs/source/_ext/pikchr_directive.py \
    docs/source/01_intro/refresh/hz_once_longer.pikchr /tmp/hz_once_longer.svg
```
