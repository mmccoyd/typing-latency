"""Chart of brightness vs time traces."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import altair as alt

from typing_latency import config
from typing_latency import trial as m_trial

from .theme import BLUES_SCALE

BRIGHTNESS_TITLE = 'Brightness vs. time after device queues first key press'
# Names the smoothing the trace has, which the config toggles
BRIGHTNESS_Y_AXIS_TITLE = (
    'Rolling mean of three ms means'
    if config.BRIGHTNESS_ROLLING_MEAN
    else 'Mean of each ms'
)


def create_brightness_chart(trial: m_trial.Trial) -> alt.Chart:
    """Return chart of the trial brightness vs time traces."""
    df_bright_mean = trial.get_bright_table()
    return (
        alt.Chart(df_bright_mean, view=alt.ViewConfig(strokeWidth=0))  # pyright: ignore[reportUnknownMemberType]  # ty: ignore[missing-attribute]
        .mark_line(size=0.5)
        .encode(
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
                title=BRIGHTNESS_Y_AXIS_TITLE,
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
        )
        .properties(
            width=400,
            title=alt.TitleParams(
                text=BRIGHTNESS_TITLE,
                anchor='start',
            ),
        )
    )
