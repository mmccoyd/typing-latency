"""Unit tests for the text lines of the graph's bottom panel."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from typing_latency.graph.bottom_text import _format_cpu_ghz


def test_cpu_ghz_from_max_mhz() -> None:
    """A known frequency shows its max in GHz, to one decimal."""
    freq = {'current': 2600, 'min': 800, 'max': 4500}
    assert _format_cpu_ghz(freq) == '@ 4.5 GHz'


def test_cpu_ghz_dashes_for_none() -> None:
    """A host that recorded no frequency shows dashes."""
    assert _format_cpu_ghz(None) == '---'


def test_cpu_ghz_dashes_for_zero_max() -> None:
    """A max of 0 is how some hosts report an unknown frequency."""
    freq = {'current': 2600, 'min': 0, 'max': 0}
    assert _format_cpu_ghz(freq) == '---'
