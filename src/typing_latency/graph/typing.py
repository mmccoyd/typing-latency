"""Chart of the typing event times."""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-Identifier: MIT

import altair as alt
import pyarrow as pa

from typing_latency import trial as m_trial


def create_typing_chart(
    trial: m_trial.Trial, color: str = 'darkred'
) -> alt.Chart:
    """Return chart of HID key press and release times."""
    del trial
    # data =

    label = pa.table({'x': [0], 'y': [0], 'label': ['Typing']})
    return (
        alt.Chart(label)  # pyright: ignore[reportUnknownMemberType]
        .mark_text(
            align='left',
            baseline='middle',
            dx=-40,
            dy=20,
            color=color,
        )
        .encode(
            x=alt.X('x:Q'),
            y=alt.Y('y:Q'),
            text=alt.Text('label:N'),
        )
    )
