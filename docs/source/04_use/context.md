# Machine context

Some context is added automatically for each test result file
by the graph and log utility,
but more might be desired to help your future self.
You can add notes to the end of each context line in the graph,
and you can add a note that appears only in the logfile.

The auto-gathered static and dynamic host data
can be seen in the graph footer and in the start of the `.json` file.
It has been kept generic.
Collecting more than that might feel like privacy invasion,
so it's left for you to provide more manually if desired.

If you wish to reduce or increase the auto-gathered context,
it's collected in `src/typing_latency/context.py`.

## Adding more context manually

The optional `--app` and `--note*` string arguments of
`tlt-graph serial` let you add context.

These strings are placed in the graph and stored in the `.json` file.

-   The `--app` string starts the graph subtitle.
-   The `--note` string follows the app string in the subtitle.
-   The `--note-b1`, `--note-b2`, `--note-b3`, and `--note-b4` strings
    append to their respective existing bottom lines.
-   The `--note-b-extra` string creates a fifth bottom line.

The `--note-log` string only gets stored in the `.json` file and
    isn't shown in the graph.

## What to add

You might consider adding:

-   Machine hardware
-   Keyboard input preprocessing utilities
-   Operating system and windowing setup
-   Editor or app you're typing in and its settings
-   Monitor and panel
-   Other software running
-   Conditions (compiling, playing audio or video)
-   Bright or dark room (as that affects brightness separation)
-   Sensor location (though its impact isn't large).
