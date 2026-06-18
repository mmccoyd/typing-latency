"""Theme elements for graphs. Color ranges etc."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import altair as alt

BLUES_SCALE = alt.Scale(
    # further from the graph's dark background color
    scheme=alt.SchemeParams(name='blues', extent=[0.1, 0.8])
)
