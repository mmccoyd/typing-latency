"""Parameters for the collection or graphing."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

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

Not applied when the run sent subsamples, as nothing smoothed is plotted.
"""

SUBSAMPLE_TRANSITIONS_PLOTTED = 6
"""How many AB transitions to plot, from the first, when the run sent
subsamples.

Plotting more than six clutters the plot.
Each millisecond carries 20 subsamples.
The histogram and latency summary still use every transition.
"""
