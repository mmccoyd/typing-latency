"""Text naming the monitor refresh period a test used and observed.

Shared by the charts that report the refresh fit,
so they word it the same way.

Functions
--------

*   `fit_hz_text(period_us) -> str`
*   `used_and_note(periods) -> tuple[str, str] | None`
*   `refresh_line(periods) -> str`
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from typing_latency.data import RefreshPeriods

TOO_FEW_OR_OFF = '(no refresh fit)'
"""Note for a test whose own fit found no period."""
LINE_LABEL = 'Refresh:'
"""Label opening the line that reports the period by itself."""


def fit_hz_text(period_us: float) -> str:
    """Return a fitted period's rate, as text, in Hz.

    Uses 2 decimal places, as tester board clocks differ in the third.
    """
    return f'{1_000_000.0 / period_us:.2f} Hz'


def used_and_note(periods: RefreshPeriods) -> tuple[str, str] | None:
    """Return the period the test presses used, and a note on its own fit.

    The first text names the period and its source, as `fit 99.99 Hz`.
    The second is what this test's fit observed, if that adds something,
    as `(observed 100.01 Hz)`, and is empty if it doesn't.

    Returns `None` before the `end` message, as on a live graph,
    as which period the test ends on isn't known yet.
    """
    hz = periods.selected_hz
    used_us = periods.final_us
    source = periods.final_source
    if hz is None or used_us is None or source is None:
        return None

    # What the presses used, as the firmware names its source. Selected uses
    # up to 3 decimal places, stripping trailing 0's or `.`
    used_fit = None
    match source:
        case 'selected':
            hz_text = f'{hz:.3f}'.rstrip('0').rstrip('.')
            used = f'selected {hz_text} Hz'
        case 'earlier_fit':
            used_fit = fit_hz_text(used_us)
            used = f'earlier fit {used_fit}'
        case 'fit':
            used_fit = fit_hz_text(used_us)
            used = f'fit {used_fit}'
        case _:
            # The stream validator rejects any other value before graphing
            msg = (
                f'monitor_period_final_source {source!r} is not a known source'
            )
            raise ValueError(msg)

    # What this test observed, omitted when it's the fit already named,
    # compared as rendered text, so to the shown decimals
    if periods.observed_us is None:
        return used, TOO_FEW_OR_OFF
    observed_fit = fit_hz_text(periods.observed_us)
    note = f'(observed {observed_fit})' if observed_fit != used_fit else ''
    return used, note


def refresh_line(periods: RefreshPeriods) -> str:
    """Return a labeled line of the period used and the note on the fit.

    Reads as `Refresh: fit 99.99 Hz (observed 100.01 Hz)`.
    Before the `end` message, as on a live graph, it's `Refresh: ---`.
    """
    texts = used_and_note(periods)
    if texts is None:
        return f'{LINE_LABEL} ---'

    # The note follows the used period only when there is one
    used, note = texts
    return f'{LINE_LABEL} {used} {note}' if note else f'{LINE_LABEL} {used}'
