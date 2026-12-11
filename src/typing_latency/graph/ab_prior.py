"""Charts of the pre A B ranges, traces, and B goal line.

Functions
--------
*   `create_ranges_chart(PreAB, color)`
*   `create_brightness_chart(PreAB, color)`
*   `create_goal_line_chart(b_goal, span, color)`
"""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-Identifier: MIT

import altair as alt
import pyarrow as pa

from typing_latency import data as m_data
from typing_latency import util


def create_ranges_chart(
    pre_ab: m_data.PreAB, *, color: str = 'green'
) -> alt.LayerChart:
    """Return chart of the A B ranges as lines outside the y axis.

    A missing range draws nothing.
    """
    x_offset = -3
    a_data = _range_table(pre_ab.a_range_original)
    b_data = _range_table(pre_ab.b_range_original)

    a_range = (
        alt.Chart(a_data)  # pyright: ignore[reportUnknownMemberType]  # ty: ignore[missing-attribute]
        .mark_line(color=color, size=2, xOffset=x_offset)
        .encode(x=alt.X('x:Q'), y=alt.Y('y:Q'))
    )
    b_range = (
        alt.Chart(b_data)  # pyright: ignore[reportUnknownMemberType]  # ty: ignore[missing-attribute]
        .mark_line(color=color, size=2, xOffset=x_offset)
        .encode(x=alt.X('x:Q'), y=alt.Y('y:Q'))
    )

    return a_range + b_range


def _range_table(bright_range: util.Range | None) -> pa.Table:
    """Return a range's vertical line at x 0, with no rows for None."""
    if bright_range is None:
        # Empty layer keeps the `+` composition typed
        return pa.table(
            {
                'x': pa.array([], type=pa.int16()),
                'y': pa.array([], type=pa.int16()),
            }
        )
    return pa.table({'x': [0, 0], 'y': [bright_range.min, bright_range.max]})


def create_brightness_chart(
    pre_ab: m_data.PreAB, *, color: str = 'green'
) -> alt.LayerChart:
    """Return chart of the a and b brightness traces."""
    # The code is left duplicated as we may want separate treatment later.
    opacity = 0.5

    a_chart = (
        alt.Chart(pre_ab.a_bright)  # pyright: ignore[reportUnknownMemberType]
        .encode(
            alt.X('time_ms:Q'),
            alt.Y('bright:Q'),
        )
        .mark_circle(opacity=opacity, color=color)
    )
    b_chart = (  # the same as a
        alt.Chart(pre_ab.b_bright)  # pyright: ignore[reportUnknownMemberType]
        .encode(
            alt.X('time_ms:Q'),
            alt.Y('bright:Q'),
        )
        .mark_circle(opacity=opacity, color=color)
    )
    return a_chart + b_chart  # ty: ignore[unsupported-operator]


def create_goal_line_chart(
    b_goal: float | None, span: util.Range | None, color: str = 'green'
) -> alt.Chart:
    """Return chart of the B goal line across `span`, in ms.

    `b_goal` is `PreAB.b_goal`, or the exact goal with subsamples.
    Returns an empty layer when there's no goal, or no span.
    """
    if b_goal is None or span is None:
        # No threshold to draw; empty layer keeps the `+` composition typed.
        data = pa.table(
            {
                'x': pa.array([], type=pa.int16()),
                'y': pa.array([], type=pa.int16()),
            }
        )
    else:
        data = pa.table(
            {
                'x': [span.min, span.max],
                'y': [b_goal, b_goal],
            }
        )
    return (
        alt.Chart(data)  # pyright: ignore[reportUnknownMemberType]  # ty: ignore[missing-attribute]
        .mark_line(color=color, size=1)
        .encode(alt.Y('y:Q'), alt.X('x:Q'))
    )
