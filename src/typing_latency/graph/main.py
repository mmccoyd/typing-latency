"""Chart of the latency trial, built from detail and summary charts.

Functions
--------

*   `create_chart(trial, *, short) -> alt.VConcatChart`
*   `save_chart(chart, file_base, file_format, scale_factor) -> None`
"""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-Identifier: MIT

import logging

import altair as alt
import pyarrow as pa

from typing_latency import data, util
from typing_latency import trial as m_trial
from typing_latency.graph import ab_prior
from typing_latency.graph import bottom_text as m_text
from typing_latency.graph import brightness as m_brightness
from typing_latency.graph import hid as m_hid
from typing_latency.graph import histogram as m_histogram

alt.theme.enable('dark')

logger = logging.getLogger(__name__)


def create_chart(
    trial: m_trial.Trial, *, short: bool = False
) -> alt.VConcatChart:
    """Return chart of the latency trial showing details and summary.

    A short chart has a less tall brightness chart and no que/ack chart,
    with the refresh fit reported in the bottom text instead.
    """
    # Data, which needs the start message to have arrived
    start = trial.start
    brightness = trial.brightness
    if start is None or brightness is None:
        msg = 'Trial has no start document to chart.'
        raise ValueError(msg)
    pre_ab = start.pre_ab
    latency = data.Latency.from_list(trial.latencies)

    # Charts

    # When showing subsamples, prep Altair and check and warn of input size
    has_subsamples = brightness.has_subsamples
    if has_subsamples:
        _prepare_subsample_display(brightness)

    # Pre AB
    pre_ranges_chart = ab_prior.create_ranges_chart(pre_ab, color='green')
    b_goal = start.b_goal_exact if has_subsamples else pre_ab.b_goal
    # Goal across the latencies, or across the samples with no latency,
    # where it shows what nothing crossed
    if latency.min is not None and latency.max is not None:
        goal_span: util.Range | None = util.Range(latency.min, latency.max)
    else:
        goal_span = brightness.time_range
    b_goal_chart = ab_prior.create_goal_line_chart(
        b_goal, goal_span, color='green'
    )

    # Detail area
    bright_chart = m_brightness.create_brightness_chart(brightness, short=short)
    mad_chart = _create_mad_chart(brightness)

    # Histogram summary
    histogram_chart = m_histogram.create_histogram_chart(latency)

    # Refresh fit for either bottom text or que/ack chart
    periods = data.RefreshPeriods.from_records(start, trial.end)

    # Bottom text
    host_chart = m_text.create_text_chart(
        trial, start, brightness.transitions, periods if short else None
    )

    context_user = trial.pre_start.user_input
    app = context_user.get('app_name', '') if context_user is not None else ''
    note = context_user.get('note', '') if context_user is not None else ''
    note = f' | {note}' if note else ''

    # Detail layers
    # Show pretraces first, but not if showing subsamples
    detail_chart = pre_ranges_chart + b_goal_chart + mad_chart + bright_chart
    if not has_subsamples:
        pre_ab_chart = ab_prior.create_brightness_chart(pre_ab, color='green')
        detail_chart = pre_ab_chart + detail_chart

    # Summary above detail, sharing the time axis, under the main title
    latency_chart: alt.VConcatChart = (
        alt.vconcat(  # pyright: ignore[reportUnknownMemberType]  # ty: ignore[missing-attribute]
            histogram_chart,
            detail_chart + host_chart,
        )
        .resolve_scale(x='shared')
        .properties(
            title=alt.TitleParams(
                text='Typing latency',
                anchor='start',
                subtitle=(f'App: {app}{note}'),
            ),
        )
    )
    if short:
        return latency_chart

    # Que/ack chart below, on its own time axis
    hid_chart = m_hid.create_hid_chart(trial.hid_times, periods)
    return alt.vconcat(latency_chart, hid_chart)


def _prepare_subsample_display(brightness: data.Brightness) -> None:
    """Lift Altair's row limit and warn when only some transitions are plotted.

    Each ms carries 20 subsamples, so even two transitions pass Altair's
    default 5,000 rows.
    """
    alt.data_transformers.disable_max_rows()  # pyright: ignore[reportUnknownMemberType]
    max_to_plot = brightness.subsamples_plotted
    sent = brightness.subsamples_sent
    if max_to_plot < sent:
        logger.warning(
            'Only plotting subsamples of first %d of %d transitions; '
            'set SUBSAMPLE_TRANSITIONS_PLOTTED for more',
            max_to_plot,
            sent,
        )


def save_chart(
    chart: alt.Chart | alt.HConcatChart | alt.VConcatChart,
    file_base: str,
    file_format: str = 'png',
    scale_factor: float = 1.0,
) -> None:
    """Save chart to current directory as PNG or SVG with scaling."""
    # Default 72 ppi times the scale seems sufficient, even for the details.
    chart.save(  # pyright: ignore[reportUnknownMemberType]
        file_base + '.' + file_format, scale_factor=scale_factor
    )


def _create_mad_chart(brightness: data.Brightness) -> alt.LayerChart:
    """Return chart of the median absolute deviations of the trial samples."""
    color = 'darkorange'
    df_mad = brightness.mad_table()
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
