"""Chart of textual comments in bottom panel."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import re
from typing import Literal

import altair as alt
import pyarrow as pa

from typing_latency import context, data
from typing_latency import trial as m_trial

from . import refresh_text

_NoteKey = Literal['note_b1', 'note_b2', 'note_b3', 'note_b4']

# Matches the fixed P<D>DT<H>H<M>M ISO 8601 form host_static.uptime
# is guaranteed to emit; schema enforces the same pattern.
_UPTIME_RE = re.compile(r'^P(\d+)DT(\d+)H(\d+)M$')


def _format_cpu_ghz(cpu_freq: dict[str, int] | None) -> str:
    """Render the max CPU frequency, in MHz, as `@ 4.5 GHz` for display.

    Returns `---` if the frequency is None or its max is 0,
    the two ways a host reports that it couldn't determine it.
    """
    cpu_max_mhz = cpu_freq['max'] if cpu_freq else 0
    return f'@ {cpu_max_mhz / 1000.0:.1f} GHz' if cpu_max_mhz else '---'


def _format_uptime(iso_uptime: str) -> str:
    """Render `P<D>DT<H>H<M>M` as `top`/`uptime` style for display.

    Returns the input unchanged if it doesn't match the fixed
    pattern, so a malformed value falls through visibly instead
    of being silently mis-rendered.
    """
    m = _UPTIME_RE.fullmatch(iso_uptime)
    if m is None:
        return iso_uptime
    days, hours, minutes = (int(x) for x in m.groups())
    hm = f'{hours}:{minutes:02d}'
    if days == 0:
        return hm
    if days == 1:
        return f'1 day, {hm}'
    return f'{days} days, {hm}'


def _prefixed_user_note(
    context_user: context.User | None, key: _NoteKey
) -> str:
    """Return user note prefixed with a pipe if it exists."""
    if context_user is None:
        return ''
    note = context_user[key]
    return f' | {note}' if note else ''


def create_text_chart(
    trial: m_trial.Trial,
    start: data.Start,
    trial_count: int,
    periods: data.RefreshPeriods | None = None,
) -> alt.LayerChart:
    """Return chart of text lines describing the context of the test.

    The context is organized with dynamic data at the top
    and more static at the bottom.
    User notes can be appended to each line.
    The refresh line is shown only if `periods` is given.

    Lines:

    -   1: load prior, cpu% during, typed pattern and n |
    -   2: ram used % of total |
    -   3: uptime, cores @ GHz | user note on hardware and screen
    -   4: tester board |
    -   Refresh: monitor refresh period used, and the test's own fit
    -   Last: extra user note
    """
    # Data sources
    static = trial.pre_start.host_static
    dynamic = trial.pre_start.host_dynamic

    # Data: line 1
    load = (
        f'{dynamic["load_one_minute"]:.2f} prior'
        if dynamic is not None
        else '---'
    )
    cpu_during = (
        trial.post_end.cpu_percent_during
        if trial.post_end is not None
        else None
    )
    cpu_during_str = (
        f'{cpu_during:3.0f}% during' if cpu_during is not None else '---'
    )
    pattern = start.pattern

    # Data: line 2
    memory_used = (
        f'{dynamic["memory_used_percent"]:3.0f}% used'
        if dynamic is not None
        else '---'
    )
    memory_total = (
        f'of {static["memory_total_mb"] / 1024:.1f} GB'
        if static is not None
        else '---'
    )

    # Data: line 3
    uptime = _format_uptime(static['uptime']) if static is not None else '---'
    cores = (
        f'{static["cpu_count_logical"] or "---"}'
        if static is not None
        else '---'
    )
    cpu_ghz = _format_cpu_ghz(dynamic['cpu_freq'] if dynamic else None)

    # Data: line 4
    tester_board = start.tester_board

    # User notes
    context_user = trial.pre_start.user_input
    note_b1 = _prefixed_user_note(context_user, 'note_b1')
    note_b2 = _prefixed_user_note(context_user, 'note_b2')
    note_b3 = _prefixed_user_note(context_user, 'note_b3')
    note_b4 = _prefixed_user_note(context_user, 'note_b4')
    note_b_extra = (
        context_user.get('note_b_extra', '') if context_user is not None else ''
    )

    # Lines as strings
    line_1 = (
        f'Load: {load}, '
        f'CPU: {cpu_during_str}, '
        f'Typed: {pattern}, n = {trial_count}'
        f'{note_b1}'
    )
    line_2 = f'RAM: {memory_used} {memory_total}{note_b2}'
    line_3 = f'Up: {uptime}, Cores: {cores} {cpu_ghz}{note_b3}'
    line_4 = f'Tester: {tester_board}{note_b4}'
    line_refresh = (
        refresh_text.refresh_line(periods) if periods is not None else ''
    )
    line_extra = note_b_extra

    # Charts
    x_indent = 0  # each line's distance in from left
    y_first_line_down = 40  # first line's distance down
    y_delta = 11  # delta down for each following line
    font_size = 9
    labels = pa.table(
        {
            'x': [0],
            'y': [0],
            'label_1': [line_1],
            'label_2': [line_2],
            'label_3': [line_3],
            'label_4': [line_4],
            'label_refresh': [line_refresh],
            'label_extra': [line_extra],
        }
    )
    chart_1 = (
        alt.Chart(labels)  # pyright: ignore[reportUnknownMemberType]  # ty: ignore[missing-attribute]
        .mark_text(
            align='left',
            dx=x_indent,
            dy=y_first_line_down,
            fontSize=font_size,
            color='white',
        )
        .encode(
            x=alt.X('x:Q'),
            y=alt.Y('y:Q'),
            text=alt.Text('label_1:N'),
        )
    )
    chart_2 = chart_1.mark_text(  # pyright: ignore[reportUnknownMemberType]
        align='left',
        dx=x_indent,
        dy=y_first_line_down + y_delta,
        fontSize=font_size,
        color='white',
    ).encode(text='label_2:N')
    chart_3 = chart_1.mark_text(  # pyright: ignore[reportUnknownMemberType]
        align='left',
        dx=x_indent,
        dy=y_first_line_down + 2 * y_delta,
        fontSize=font_size,
        color='white',
    ).encode(text='label_3:N')
    chart_4 = chart_1.mark_text(  # pyright: ignore[reportUnknownMemberType]
        align='left',
        dx=x_indent,
        dy=y_first_line_down + 3 * y_delta,
        fontSize=font_size,
        color='white',
    ).encode(text='label_4:N')

    layered = chart_1 + chart_2 + chart_3 + chart_4

    # Optional lines follow the fixed four, each one present a step lower
    y_steps = 4
    optional_lines = (
        ('label_refresh', line_refresh),
        ('label_extra', line_extra),
    )
    for label, line in optional_lines:
        if not line:
            continue
        layered += chart_1.mark_text(  # pyright: ignore[reportUnknownMemberType]
            align='left',
            dx=x_indent,
            dy=y_first_line_down + y_steps * y_delta,
            fontSize=font_size,
            color='white',
        ).encode(text=f'{label}:N')
        y_steps += 1

    return layered
