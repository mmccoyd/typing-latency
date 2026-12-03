# Trace charts for explaining refresh

This Pikchr code lays out synthetic graphs to
help explain the refresh model
in the user `monitor_refresh.md` page.

A general graph format is defined
plus macros for adding Pre `A` `B` range marks, `B` goal line, and traces.

The user page sets the stage for the example graphs and
describes each graph for the user.
As such it's the first thing to read for understanding
or creating the graphs.

The documents within this `refresh/` folder refine
that user level description to the exact specifics for the graphing
framework and the example graphs themselves.

## File structure

-   `README.md`: this overview
-   `EXAMPLES_LIST.md`: extra details needed for each graph
-   `MECHANISM.md`: spec for the drawing
-   `<example_name>.pikchr`: for each example plot: `ideal`, the four
    static `hz_once_*`, and the adaptive `adaptive_resync_only`,
    `adaptive_initial`, and `adaptive_following`
-   `include/`
    -   `colors.pikchr`: colors to match the graph utility
    -   `frame.pikchr`: axis and labels
    -   `traces.pikchr`: macros to draw Pre A B ranges, goal line, and traces
    -   `sync_model.pikchr`: shared setup for the examples that sync the
        refresh start, the `hz_once_*` and `adaptive_*` examples
    -   `hz_once_model.pikchr`: press macro for the `hz_once_*` examples,
        the static model's accumulating drift
    -   `adaptive_model.pikchr`: press macro for the `adaptive_*`
        examples, the resync each pass and the fit's adoption

