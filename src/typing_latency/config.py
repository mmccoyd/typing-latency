"""Parameters for the collection or graphing."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

GRAPH_SHORT = False
"""Omit the que/ack bottom graph and use a less tall brightness graph.

Default is false, the full graph.
This is the default of the `--short` option, which overrides it
as `--short` or `--no-short`.

-   True uses a less tall brightness chart and omits the que/ack chart,
    with the refresh fit reported in the bottom text instead.
-   False shows the full brightness chart and the que/ack chart.
"""

HISTOGRAM_STEP_SIZE_MS = 2
"""Width of the graph's histogram bins.

-   Default is 2, which works best for modest sample size,
    such as the firmware's default 30 samples.
-   1 works best for large sample size,
    but is too spiky from noise at modest sample sizes.
"""

BRIGHTNESS_ROLLING_MEAN = True
"""Smooth the brightness traces, the AB ones and the A and B dots before
them, with a rolling mean of three samples.

Default is true, as it smooths out the display of a hand held test,
which is the more common type.

-   True smooths over 3 ms.
-   False plots the per-ms means as sent, each already an average over
    its millisecond.

Not applied when the run sent subsamples, as then nothing smoothed is plotted.
"""

SUBSAMPLE_TRANSITIONS_PLOTTED = 6
"""How many AB transitions to plot, when the run includes subsamples.

Plotting more than six clutters the plot, and three, one pass,
gives the cleanest view.
The histogram and latency summary still use every transition.
"""
