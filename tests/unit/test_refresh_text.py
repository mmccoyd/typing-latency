"""Unit tests for the refresh period line of the bottom text."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from typing_latency.data import RefreshPeriods
from typing_latency.graph.refresh_text import refresh_line

# Selected period at 100 Hz, and fits of about 99.99 and 99.40 Hz
SELECTED_US = 10000.0
FIT_US = 10001.176
OTHER_FIT_US = 10060.0


def test_no_rate_for_older_captures() -> None:
    """A capture without the keys shows the line as unknown."""
    assert refresh_line(RefreshPeriods()) == 'Refresh: ---'


def test_live_before_end() -> None:
    """Before `end`, the line names no period."""
    periods = RefreshPeriods(selected_hz=100, start_us=SELECTED_US)
    assert refresh_line(periods) == 'Refresh: ---'


def test_selected_without_a_fit() -> None:
    """No fit on the selected rate says there's no refresh fit."""
    periods = RefreshPeriods(100, SELECTED_US, SELECTED_US, 'selected', None)
    assert refresh_line(periods) == 'Refresh: selected 100 Hz (no refresh fit)'


def test_fit_adopted_stands_alone() -> None:
    """A fit the presses used isn't repeated as observed."""
    periods = RefreshPeriods(100, SELECTED_US, FIT_US, 'fit', FIT_US)
    assert refresh_line(periods) == 'Refresh: fit 99.99 Hz'


def test_earlier_fit_with_a_fit_not_adopted() -> None:
    """An earlier fit kept over this test's unadopted fit shows both."""
    periods = RefreshPeriods(100, FIT_US, FIT_US, 'earlier_fit', OTHER_FIT_US)
    assert refresh_line(periods) == (
        'Refresh: earlier fit 99.99 Hz (observed 99.40 Hz)'
    )
