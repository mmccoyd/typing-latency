"""Chart of brightness vs time traces."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import altair as alt

from typing_latency import config, data

from .theme import BLUES_SCALE

WIDTH = 400  # Altair default is 400
"""Graph width."""
HEIGHT_NORMAL = 300  # Altair default is 300
"""Graph height normally."""
HEIGHT_SHORT = 200
"""Graph height if short graph argument is chosen."""

BRIGHTNESS_TITLE = 'Brightness vs. time after device queues first key press'
# Names the smoothing the trace has, which the config toggles
BRIGHTNESS_Y_AXIS_TITLE = (
    'Rolling mean of three ms means (ADC counts 0-4095)'
    if config.BRIGHTNESS_ROLLING_MEAN
    else 'Mean of each ms (ADC counts 0-4095)'
)
# The exact display: every subsample, unsmoothed, in fractional codes
SUBSAMPLE_Y_AXIS_TITLE = 'Trimmed mean per subsample (ADC counts 0-4095)'


def create_brightness_chart(
    brightness: data.Brightness, *, short: bool = False
) -> alt.Chart:
    """Return chart of the trial brightness vs time traces.

    The ms means are shown as lines.
    Subsample means are shown as fine points, if they're shown instead,
    as they jump around more.
    A short chart is less tall.
    """
    # Title and samples
    if brightness.has_subsamples:
        df_bright = brightness.subsample_table()
        y_title = SUBSAMPLE_Y_AXIS_TITLE
    else:
        df_bright = brightness.table()
        y_title = BRIGHTNESS_Y_AXIS_TITLE

    base = alt.Chart(df_bright, view=alt.ViewConfig(strokeWidth=0))  # pyright: ignore[reportUnknownMemberType]
    # Mark: line unless have subsamples
    marked = (
        base.mark_point(filled=True, size=2, opacity=0.8)
        if brightness.has_subsamples
        else base.mark_line(size=0.5)
    )

    return marked.encode(  # ty: ignore[missing-attribute]
        x=alt.X(
            'time_ms',
            title='Milliseconds',
            axis=alt.Axis(
                offset=3,
                ticks=False,
                domain=False,
                # Grid for multiples of 10 ms, finer grid is lighter
                gridOpacity=alt.condition(
                    'datum.value % 10', alt.value(0.18), alt.value(0.5)
                ),
                # Labels for multiples of 10 ms
                labelExpr="datum.value % 10 === 0 ? datum.label : ''",
            ),
        ),
        y=alt.Y(
            'bright',
            title=y_title,
            axis=alt.Axis(
                offset=3,
                # Deemphasize axis, as its values are just relative
                domain=False,
                grid=False,
                labelOpacity=0.5,
                ticks=False,
                # Title at top and subdued
                titleY=-10,
                titleAngle=0,
                titleAlign='left',
                titleOpacity=0.5,
            ),
        ),
        detail='series:N',
        color=alt.Color(
            'sub_interval',
            title='Subinterval',
            legend=None,
            scale=BLUES_SCALE,
        ),
        tooltip=['series'],
    ).properties(
        width=WIDTH,
        height=HEIGHT_SHORT if short else HEIGHT_NORMAL,
        title=alt.TitleParams(
            text=BRIGHTNESS_TITLE,
            anchor='start',
        ),
    )
