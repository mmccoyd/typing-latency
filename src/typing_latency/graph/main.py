"""Chart of the latency trial, built from detail and summary charts.

Functions
--------

*   `create_chart(trial) -> alt.VConcatChart`
*   `save_chart(chart, file_base, file_format, scale_factor) -> None`
"""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-Identifier: MIT

import altair as alt
import pyarrow as pa

from typing_latency import trial as m_trial
from typing_latency.graph import ab_prior
from typing_latency.graph import bottom_text as m_text
from typing_latency.graph import brightness as m_brightness
from typing_latency.graph import hid as m_hid
from typing_latency.graph import histogram as m_histogram

alt.theme.enable('dark')


def create_chart(trial: m_trial.Trial) -> alt.VConcatChart:
    """Return chart of the latency trial showing details and summary."""
    # Data
    pre_ab = trial.get_pre_ab()
    latency = trial.get_latency()

    # Charts

    # Pre AB
    pre_ab_chart = ab_prior.create_brightness_chart(pre_ab, color='green')
    pre_ranges_chart = ab_prior.create_ranges_chart(pre_ab, color='green')
    b_goal_chart = ab_prior.create_goal_line_chart(
        pre_ab, latency, color='green'
    )

    # Detail area
    bright_chart = m_brightness.create_brightness_chart(trial)
    mad_chart = _create_mad_chart(trial)

    # Histogram summary
    histogram_chart = m_histogram.create_histogram_chart(latency)

    host_chart = m_text.create_text_chart(trial)

    hid_chart = m_hid.create_hid_chart(trial)

    context_user = trial.get_context_user()
    app = context_user.get('app_name', '') if context_user is not None else ''
    note = context_user.get('note', '') if context_user is not None else ''
    note = f' | {note}' if note else ''

    return alt.vconcat(
        alt.vconcat(  # pyright: ignore[reportUnknownMemberType]
            histogram_chart,
            pre_ab_chart
            + pre_ranges_chart
            + b_goal_chart
            + mad_chart
            + bright_chart
            + host_chart,
        )
        .resolve_scale(x='shared')
        .properties(
            title=alt.TitleParams(
                text='Typing latency',
                anchor='start',
                subtitle=(f'App: {app}{note}'),
            ),
        ),
        hid_chart,
    )


def save_chart(
    chart: alt.Chart | alt.HConcatChart | alt.VConcatChart,
    file_base: str,
    file_format: str = 'png',
    scale_factor: float = 1.0,
) -> None:
    """Save chart to current directory as PNG or SVG with scaling."""
    chart.save(  # pyright: ignore[reportUnknownMemberType]
        file_base + '.' + file_format, ppi=150, scale_factor=scale_factor
    )


def _create_mad_chart(trial: m_trial.Trial) -> alt.LayerChart:
    """Return chart of the median absolute deviations of the trial samples."""
    color = 'darkorange'
    df_mad = trial.get_mad()
    mad = (
        alt.Chart(df_mad)  # pyright: ignore[reportUnknownMemberType]  # ty: ignore[missing-attribute]
        .mark_point(filled=True, size=5, opacity=0.5, color=color)
        .encode(
            x=alt.X('time_ms', title=''),
            y=alt.Y('mad', title=''),
            tooltip=['time_ms', 'mad', 'series'],
        )
    )
    mad_label = pa.table({'x': [0], 'y': [1], 'label': ['MAD']})
    text_chart = (
        alt.Chart(mad_label)  # pyright: ignore[reportUnknownMemberType]  # ty: ignore[missing-attribute]
        .mark_text(
            align='left',
            baseline='middle',
            dx=-35,
            dy=0,
            color=color,
        )
        .encode(
            x=alt.X('x:Q'),
            y=alt.Y('y:Q'),
            text=alt.Text('label:N'),
        )
    )
    return mad + text_chart
