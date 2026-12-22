"""Unit tests for the refresh period subtitle of the HID chart."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import json
import pathlib

import pytest

from typing_latency.data import End, RefreshPeriods, Start
from typing_latency.graph.hid import create_subtitle

SIMPLE_LOG = (
    pathlib.Path(__file__).parent.parent / 'data/simple_log/simple_log.json'
)

# Selected period at 100 Hz, and fits of about 99.99 and 99.40 Hz
SELECTED_US = 10000.0
FIT_US = 10001.176
OTHER_FIT_US = 10060.0


def test_no_rate_for_older_captures() -> None:
    """A capture without the keys names no rate."""
    assert create_subtitle(RefreshPeriods()) == 'Within the monitor refresh'


def test_live_before_end() -> None:
    """Before `end`, the subtitle names no period."""
    periods = RefreshPeriods(selected_hz=100, start_us=SELECTED_US)
    assert create_subtitle(periods) == 'Within the monitor refresh'


# The six cases of the source, and whether this test's fit was reported


def test_selected_without_a_fit() -> None:
    """No fit on the selected rate says the observed is inconsistent."""
    periods = RefreshPeriods(144, 6944.4443, 6944.4443, 'selected', None)
    assert create_subtitle(periods) == (
        'Within the selected 144 Hz monitor refresh (observed is inconsistent)'
    )


def test_selected_with_a_fit_not_adopted() -> None:
    """A fit that stayed unadopted shows beside the selected rate."""
    periods = RefreshPeriods(100, SELECTED_US, SELECTED_US, 'selected', FIT_US)
    assert create_subtitle(periods) == (
        'Within the selected 100 Hz monitor refresh (observed 99.99 Hz)'
    )


def test_earlier_fit_without_a_fit() -> None:
    """An earlier fit this test couldn't confirm is named as earlier."""
    periods = RefreshPeriods(100, FIT_US, FIT_US, 'earlier_fit', None)
    assert create_subtitle(periods) == (
        'Within the earlier fit 99.99 Hz monitor refresh'
        ' (observed is inconsistent)'
    )


def test_earlier_fit_with_a_fit_not_adopted() -> None:
    """An earlier fit kept over this test's unadopted fit shows both."""
    periods = RefreshPeriods(100, FIT_US, FIT_US, 'earlier_fit', OTHER_FIT_US)
    assert create_subtitle(periods) == (
        'Within the earlier fit 99.99 Hz monitor refresh (observed 99.40 Hz)'
    )


def test_fit_adopted_then_lost() -> None:
    """A fit adopted, then gone by the end, is still this test's fit."""
    periods = RefreshPeriods(100, SELECTED_US, FIT_US, 'fit', None)
    assert create_subtitle(periods) == (
        'Within the fit 99.99 Hz monitor refresh (observed is inconsistent)'
    )


def test_fit_adopted_and_agreeing() -> None:
    """An adopted fit that this test's final fit agrees with is named once."""
    periods = RefreshPeriods(100, SELECTED_US, FIT_US, 'fit', FIT_US + 0.04)
    assert create_subtitle(periods) == 'Within the fit 99.99 Hz monitor refresh'


def test_fit_adopted_then_moved() -> None:
    """An adopted fit the final fit moved from shows both."""
    periods = RefreshPeriods(100, SELECTED_US, FIT_US, 'fit', OTHER_FIT_US)
    assert create_subtitle(periods) == (
        'Within the fit 99.99 Hz monitor refresh (observed 99.40 Hz)'
    )


# The source decides, not a comparison of periods


def test_earlier_fit_equal_to_selected_reads_as_earlier_fit() -> None:
    """An earlier fit at the selected period still says a fit confirmed it."""
    periods = RefreshPeriods(100, SELECTED_US, SELECTED_US, 'earlier_fit', None)
    assert create_subtitle(periods).startswith(
        'Within the earlier fit 100.00 Hz monitor refresh'
    )


def test_fit_equal_to_start_reads_as_fit() -> None:
    """An adopted fit at the earlier fit's period is still this test's."""
    periods = RefreshPeriods(100, FIT_US, FIT_US, 'fit', FIT_US)
    assert create_subtitle(periods) == 'Within the fit 99.99 Hz monitor refresh'


def test_float32_selected_period_reads_as_selected() -> None:
    """The wire's float32 rounding of the period doesn't read as a fit."""
    periods = RefreshPeriods(60, 16666.666, 16666.666, 'selected', None)
    assert create_subtitle(periods).startswith(
        'Within the selected 60 Hz monitor refresh'
    )


def test_unknown_source_is_an_error() -> None:
    """A source the schema doesn't list is a fault, not a silent label."""
    periods = RefreshPeriods(100, FIT_US, FIT_US, 'guess', None)
    with pytest.raises(ValueError, match='guess'):
        create_subtitle(periods)


def test_selected_rate_trims_decimals() -> None:
    """A fractional selected rate keeps its digits, without trailing 0's."""
    period = 1_000_000.0 / 59.94
    periods = RefreshPeriods(59.94, period, period, 'selected', None)
    assert create_subtitle(periods).startswith(
        'Within the selected 59.94 Hz monitor refresh'
    )


def test_real_stream_reads_keys() -> None:
    """The keys in a current capture reach the label."""
    # Concatenated JSON documents
    text = SIMPLE_LOG.read_text()
    decoder = json.JSONDecoder()
    start: Start | None = None
    end: End | None = None
    index = 0
    while (index := _skip_space(text, index)) < len(text):
        doc, index = decoder.raw_decode(text, index)
        if doc.get('type') == 'start':
            start = Start.from_doc(doc)
        elif doc.get('type') == 'end':
            end = End.from_doc(doc)

    assert start is not None
    periods = RefreshPeriods.from_records(start, end)
    assert periods.start_us == 10000
    assert create_subtitle(periods).startswith('Within the fit ')


def _skip_space(text: str, index: int) -> int:
    """Return the index of the next non-whitespace character."""
    while index < len(text) and text[index].isspace():
        index += 1
    return index
