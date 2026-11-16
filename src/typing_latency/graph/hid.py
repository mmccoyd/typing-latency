"""Graph HID queuing and acknowledgement times."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import altair as alt
import pyarrow as pa

from typing_latency.data import RefreshPeriods
from typing_latency.trial import Trial

from .theme import BLUES_SCALE

TITLE = 'USB queue and acknowledge of the press of each first key'
X_AXIS_TITLE = 'Milliseconds'
Y_AXIS_TITLE_OPEN = 'Within the'
Y_AXIS_TITLE_CLOSE = 'monitor refresh'
OBSERVED_INCONSISTENT = '(observed is inconsistent)'


def _fit_hz_text(period_us: float) -> str:
    """Return a fitted period's rate, as text, in Hz.

    Uses 2 decimal places, as tester board clocks differ in the third.
    """
    return f'{1_000_000.0 / period_us:.2f} Hz'


def create_subtitle(periods: RefreshPeriods) -> str:
    """Return subtitle naming the refresh period the test presses used.

    Adds what this test's fit observed, if that adds something.
    Before the `end` message, as on a live graph, it names no period,
    as which one the test ends on isn't known yet.
    """
    hz = periods.selected_hz
    used_us = periods.final_us
    source = periods.final_source
    if hz is None or used_us is None or source is None:
        return f'{Y_AXIS_TITLE_OPEN} {Y_AXIS_TITLE_CLOSE}'

    # What the presses used, as the firmware names its source. Selected uses
    # up to 3 decimal places, stripping trailing 0's or `.`
    used_fit = None
    match source:
        case 'selected':
            hz_text = f'{hz:.3f}'.rstrip('0').rstrip('.')
            used = f'selected {hz_text} Hz'
        case 'earlier_fit':
            used_fit = _fit_hz_text(used_us)
            used = f'earlier fit {used_fit}'
        case 'fit':
            used_fit = _fit_hz_text(used_us)
            used = f'fit {used_fit}'
        case _:
            # The stream validator rejects any other value before graphing
            msg = (
                f'monitor_period_final_source {source!r} is not a known source'
            )
            raise ValueError(msg)
    parts = [Y_AXIS_TITLE_OPEN, used, Y_AXIS_TITLE_CLOSE]

    # What this test observed, omitted when it's the fit already named,
    # compared as rendered text, so to the shown decimals
    observed_fit = None
    if periods.observed_us is not None:
        observed_fit = _fit_hz_text(periods.observed_us)
    if observed_fit is None:
        parts.append(OBSERVED_INCONSISTENT)
    elif observed_fit != used_fit:
        parts.append(f'(observed {observed_fit})')

    return ' '.join(parts)


def create_hid_chart(trial: Trial) -> alt.Chart:
    """Return chart of HID times, spread over refresh interval.

    X axis is delay within refresh interval, in milliseconds.
    Y axis has a row of points for each of
    press, press ack, release, and release ack,
    Points of the same transition series are connected by lines.
    """
    df_hid_times = trial.get_hid_times()  # combine_chunks here did no good

    # Wide table columns
    series = df_hid_times['series'].combine_chunks()
    sub_interval = df_hid_times['sub_interval'].combine_chunks()
    press = df_hid_times['press'].combine_chunks()
    press_ack = df_hid_times['press_ack'].combine_chunks()

    # Tall columns
    rows_in_wide = len(df_hid_times)
    columns_from_wide = 2
    ids = pa.concat_arrays([series] * columns_from_wide)
    sub_interval = pa.concat_arrays([sub_interval] * columns_from_wide)
    value_types = pa.array(['press'] * rows_in_wide + ['ack'] * rows_in_wide)
    times = pa.concat_arrays([press, press_ack])
    axis_sort_order = ['press', 'ack']

    # Tall table
    df_tall = pa.Table.from_arrays(
        [ids, sub_interval, value_types, times],
        schema=pa.schema(
            [
                ('id', pa.uint16()),
                ('sub_interval', pa.uint16()),
                ('value_type', pa.string()),
                ('time_ms', pa.float64()),  # for Altair compatibility
            ]
        ),
    )

    # Create the chart

    x_axis = alt.X(
        'time_ms:Q',
        title=X_AXIS_TITLE,
        axis=alt.Axis(offset=3, ticks=False, gridOpacity=0.5, domain=False),
    )
    y_axis = alt.Y(
        'value_type_str:N',
        sort=axis_sort_order,
        title=create_subtitle(trial.get_refresh_periods()),
        axis=alt.Axis(
            offset=35,
            domain=False,
            grid=False,
            labelAlign='left',
            ticks=False,
            titleY=-10,
            titleAngle=0,
            titleAlign='left',
            titleOpacity=0.5,
        ),
    )

    # Create line chart
    return (
        alt.Chart(df_tall, view=alt.ViewConfig(strokeWidth=0))  # pyright: ignore[reportUnknownMemberType]  # ty: ignore[missing-attribute]
        .transform_calculate(value_type_str='toString(datum.value_type)')
        .encode(
            x=x_axis,
            y=y_axis,
            detail=alt.Detail('id:N'),
            # Use color to show the sub_interval for the press series
            color=alt.condition(
                alt.datum.value_type == 'press',
                alt.Color(
                    'sub_interval:N',
                    legend=None,
                    scale=BLUES_SCALE,
                ),
                alt.value('lightgray'),
            ),
            tooltip=[
                'id',
                alt.Tooltip('value_type_str:N', title='transition'),
                alt.Tooltip('time_us:Q', title='μs'),
            ],
        )
        .mark_line(
            strokeCap='round',
            strokeWidth=0.5,
            point=alt.OverlayMarkDef(filled=True, size=15),
        )
        .properties(
            height=25,
            width=400,
            title=alt.TitleParams(text=TITLE, anchor='start'),
        )
    )
