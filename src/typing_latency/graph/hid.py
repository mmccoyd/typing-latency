"""Graph HID queuing and acknowledgement times."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import altair as alt
import pyarrow as pa

from typing_latency.trial import Trial

from .theme import BLUES_SCALE

TITLE = 'USB queue and acknowledge of the press of each first key'
X_AXIS_TITLE = 'Milliseconds'
y_axis_title_template = 'Within the assumed {}monitor refresh interval'


def _create_subtitle(hz: float | None) -> str:
    """Return subtitle with the selected refresh rate filled in.

    Uses up to 3 decimal places, striping trailing 0's or `.`.
    """
    if hz is None:
        return y_axis_title_template.format('')

    hz_text = f'{hz:.3f}'.rstrip('0').rstrip('.')
    return y_axis_title_template.format(f'{hz_text} Hz ')


def create_hid_chart(trial: Trial) -> alt.Chart:
    """Return chart of HID times, spread over refresh interval.

    X axis is delay within refresh interval, in milliseconds.
    Y axis has a row of points for each of
    press, press ack, release, and release ack,
    Points of the same transition series are connected by lines.
    """
    df_hid_times = trial.get_hid_times()  # combine_chunks here did no good
    selected_hz = trial.get_selected_refresh_hz()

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
        title=_create_subtitle(selected_hz),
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
        alt.Chart(df_tall, view=alt.ViewConfig(strokeWidth=0))  # pyright: ignore[reportUnknownMemberType]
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
