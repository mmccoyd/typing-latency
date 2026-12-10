"""Histogram of the latency values, with min median max values."""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-Identifier: MIT

import altair as alt

from typing_latency import config, data


def create_histogram_chart(latency: data.Latency) -> alt.Chart:
    """Return histogram chart of the values with min, median, and max labeled.

    Args:
        latency: The latency values to graph.

    Returns:
        A histogram chart of each latency value with no decorations besides
        value labels below the minimum, median, and maximum.

    """
    # Labels only for statistics there are, none with no latencies
    stats = [latency.min, latency.median, latency.max]
    minimal_x_axis = alt.Axis(
        domain=False,
        grid=False,
        offset=3,
        ticks=False,
        title=None,
        values=[s for s in stats if s is not None],
    )
    minimal_y_axis = alt.Axis(
        domain=False,
        grid=True,
        gridOpacity=0.5,
        ticks=False,
        format='%',
        title=None,
        titleOpacity=0.5,
        labels=True,
        labelOpacity=0.5,
    )

    return (
        alt.Chart(  # pyright: ignore[reportUnknownMemberType]  # ty: ignore[missing-attribute]
            latency.latency,
            view=alt.ViewConfig(strokeWidth=0),  # No outer border
        )
        .transform_bin(
            ['bin_min', 'bin_max'],
            'latency',
            bin=alt.Bin(
                step=config.HISTOGRAM_STEP_SIZE_MS,
            ),
        )
        .transform_aggregate(count='count()', groupby=['bin_min', 'bin_max'])
        .transform_joinaggregate(total='sum(count)')
        .transform_calculate(percent='datum.count / datum.total')
        .mark_bar()
        .encode(
            x=alt.X('bin_min:Q', bin='binned', axis=minimal_x_axis),
            x2='bin_max',
            y=alt.Y('percent:Q', axis=minimal_y_axis),
        )
        .properties(
            height=45,
        )
    )
