"""Unit tests for the refresh period subtitle of the HID chart."""

import json
import pathlib

from typing_latency.data import RefreshPeriods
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
    assert create_subtitle(RefreshPeriods(100)) == 'Within the monitor refresh'


def test_fit_in_use() -> None:
    """An adopted fit that this test's fit agrees with is named once."""
    periods = RefreshPeriods(100, FIT_US, FIT_US + 0.04)
    assert create_subtitle(periods) == 'Within the fit 99.99 Hz monitor refresh'


def test_fit_not_adopted() -> None:
    """A fit that stayed unadopted shows beside the selected rate."""
    periods = RefreshPeriods(100, SELECTED_US, FIT_US)
    assert create_subtitle(periods) == (
        'Within the selected 100 Hz monitor refresh (observed 99.99 Hz)'
    )


def test_no_fit() -> None:
    """No fit on the selected rate says the observed is inconsistent."""
    periods = RefreshPeriods(144, 6944.4443, None)
    assert create_subtitle(periods) == (
        'Within the selected 144 Hz monitor refresh (observed is inconsistent)'
    )


def test_carried_fit_without_a_fit_this_test() -> None:
    """A carried fit this test couldn't confirm is an earlier one."""
    periods = RefreshPeriods(100, FIT_US, None)
    assert create_subtitle(periods) == (
        'Within the earlier fit 99.99 Hz monitor refresh'
        ' (observed is inconsistent)'
    )


def test_fit_in_use_disagrees_with_observed() -> None:
    """A carried fit this test's fit disagrees with shows both."""
    periods = RefreshPeriods(100, FIT_US, OTHER_FIT_US)
    assert create_subtitle(periods) == (
        'Within the fit 99.99 Hz monitor refresh (observed 99.40 Hz)'
    )


def test_selected_rate_trims_decimals() -> None:
    """A fractional selected rate keeps its digits, without trailing 0's."""
    periods = RefreshPeriods(59.94, 1_000_000.0 / 59.94, None)
    assert create_subtitle(periods).startswith(
        'Within the selected 59.94 Hz monitor refresh'
    )


def test_float32_selected_period_reads_as_selected() -> None:
    """The wire's float32 rounding of the period doesn't read as a fit."""
    periods = RefreshPeriods(60, 16666.666, None)
    assert create_subtitle(periods).startswith(
        'Within the selected 60 Hz monitor refresh'
    )


def test_real_stream_reads_keys() -> None:
    """The keys in a current capture reach the label."""
    # Concatenated JSON documents
    text = SIMPLE_LOG.read_text()
    decoder = json.JSONDecoder()
    periods = RefreshPeriods()
    index = 0
    while (index := _skip_space(text, index)) < len(text):
        doc, index = decoder.raw_decode(text, index)
        if doc.get('type') == 'start':
            periods.add_start(doc)
        elif doc.get('type') == 'end':
            periods.add_end(doc)

    assert create_subtitle(periods).startswith('Within the fit ')


def _skip_space(text: str, index: int) -> int:
    """Return the index of the next non-whitespace character."""
    while index < len(text) and text[index].isspace():
        index += 1
    return index
