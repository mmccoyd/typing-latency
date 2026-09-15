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
