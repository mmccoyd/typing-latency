"""Unit tests for `typing_latency.data.pre_ab`."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import pytest

from typing_latency import config, util
from typing_latency.data.pre_ab import PreAB


def test_from_doc_a_less_than_b(monkeypatch: pytest.MonkeyPatch) -> None:
    """Docstring example: A below B; ranges and b_goal come from the device."""
    monkeypatch.setattr(config, 'BRIGHTNESS_ROLLING_MEAN', False)
    doc = {
        'bright_a_base_mean': [9, 12, 15, 12, 9],
        'bright_a_base_range': {'min': 8, 'max': 16},
        'bright_b_base_mean': [30, 33, 36, 33, 30],
        'bright_b_base_range': {'min': 29, 'max': 37},
        'bright_b_goal': 25,
    }
    pre = PreAB.from_doc(doc)

    # The bars are the device's ranges, wider than the dots they contain
    assert pre.a_range_original == util.Range(8, 16)
    assert pre.b_range_original == util.Range(29, 37)
    assert pre.overlap is False
    # Taken verbatim from the device, not re-derived
    assert pre.b_goal == 25

    # The dots are the means as sent
    a_table = pre.a_bright.to_pydict()
    assert a_table['time_ms'] == [0, 1, 2, 3, 4]
    assert a_table['bright'] == pytest.approx([9, 12, 15, 12, 9])

    b_table = pre.b_bright.to_pydict()
    assert b_table['time_ms'] == [0, 1, 2, 3, 4]
    assert b_table['bright'] == pytest.approx([30, 33, 36, 33, 30])


def test_from_doc_rolling_toggle_smooths_the_dots(
    monkeypatch: pytest.MonkeyPatch,
) -> None:
    """Docstring example with the toggle on: the dots roll by three."""
    monkeypatch.setattr(config, 'BRIGHTNESS_ROLLING_MEAN', True)
    doc = {
        'bright_a_base_mean': [9, 12, 15, 12, 9],
        'bright_a_base_range': {'min': 8, 'max': 16},
        'bright_b_base_mean': [30, 33, 36, 33, 30],
        'bright_b_base_range': {'min': 29, 'max': 37},
        'bright_b_goal': 25,
    }
    pre = PreAB.from_doc(doc)

    a_table = pre.a_bright.to_pydict()
    assert a_table['bright'] == pytest.approx([10, 12, 13, 12, 10])
    b_table = pre.b_bright.to_pydict()
    assert b_table['bright'] == pytest.approx([31, 33, 34, 33, 31])
    # The bars don't smooth; they're the device's
    assert pre.a_range_original == util.Range(8, 16)
    assert pre.b_range_original == util.Range(29, 37)


def test_from_doc_a_greater_than_b(monkeypatch: pytest.MonkeyPatch) -> None:
    """Flipped: A above B; b_goal still comes from the device."""
    monkeypatch.setattr(config, 'BRIGHTNESS_ROLLING_MEAN', False)
    doc = {
        'bright_a_base_mean': [30, 33, 36, 33, 30],
        'bright_a_base_range': {'min': 29, 'max': 37},
        'bright_b_base_mean': [9, 12, 15, 12, 9],
        'bright_b_base_range': {'min': 8, 'max': 16},
        'bright_b_goal': 20,
    }
    pre = PreAB.from_doc(doc)

    assert pre.a_range_original == util.Range(29, 37)
    assert pre.b_range_original == util.Range(8, 16)
    assert pre.overlap is False
    assert pre.b_goal == 20

    a_table = pre.a_bright.to_pydict()
    assert a_table['time_ms'] == [0, 1, 2, 3, 4]
    assert a_table['bright'] == pytest.approx([30, 33, 36, 33, 30])

    b_table = pre.b_bright.to_pydict()
    assert b_table['time_ms'] == [0, 1, 2, 3, 4]
    assert b_table['bright'] == pytest.approx([9, 12, 15, 12, 9])


def test_from_doc_overlap_full(monkeypatch: pytest.MonkeyPatch) -> None:
    """A and B ranges intersect across many values — overlap, no goal."""
    monkeypatch.setattr(config, 'BRIGHTNESS_ROLLING_MEAN', False)
    doc = {
        'bright_a_base_mean': [9, 12, 15, 18, 21],
        'bright_a_base_range': {'min': 9, 'max': 21},
        'bright_b_base_mean': [15, 18, 21, 24, 27],
        'bright_b_base_range': {'min': 15, 'max': 27},
        'bright_b_goal': 18,
    }
    pre = PreAB.from_doc(doc)

    assert pre.a_range_original == util.Range(9, 21)
    assert pre.b_range_original == util.Range(15, 27)
    # Ranges share the integers 15-21.
    assert pre.overlap is True
    # Overlap drops the line even though the device sent a b_goal.
    assert pre.b_goal is None

    # The dots are still calculated.
    a_table = pre.a_bright.to_pydict()
    assert a_table['time_ms'] == [0, 1, 2, 3, 4]
    assert a_table['bright'] == pytest.approx([9, 12, 15, 18, 21])

    b_table = pre.b_bright.to_pydict()
    assert b_table['time_ms'] == [0, 1, 2, 3, 4]
    assert b_table['bright'] == pytest.approx([15, 18, 21, 24, 27])


def test_from_doc_overlap_shared_endpoint() -> None:
    """A.max == B.min — shared integer counts as overlap."""
    doc = {
        'bright_a_base_mean': [9, 12, 15, 12, 9],
        'bright_a_base_range': {'min': 9, 'max': 15},
        'bright_b_base_mean': [15, 18, 21, 18, 15],
        'bright_b_base_range': {'min': 15, 'max': 21},
        'bright_b_goal': 15,
    }
    pre = PreAB.from_doc(doc)

    assert pre.a_range_original == util.Range(9, 15)
    assert pre.b_range_original == util.Range(15, 21)
    # Single shared integer (15) is still overlap.
    assert pre.overlap is True
    # Overlap drops the line even though the device sent a b_goal.
    assert pre.b_goal is None


def test_from_doc_overlap_is_of_the_ranges_not_the_dots() -> None:
    """The device's ranges can overlap where the dots they contain don't."""
    doc = {
        'bright_a_base_mean': [10, 11, 10],
        'bright_a_base_range': {'min': 8, 'max': 14},
        'bright_b_base_mean': [16, 17, 16],
        'bright_b_base_range': {'min': 13, 'max': 19},
        'bright_b_goal': 13,
    }
    pre = PreAB.from_doc(doc)

    assert pre.overlap is True
    assert pre.b_goal is None


def test_from_doc_touching() -> None:
    """A.max + 1 == B.min — adjacent integers, no overlap; goal at B.min."""
    doc = {
        'bright_a_base_mean': [3, 4],
        'bright_a_base_range': {'min': 2, 'max': 5},
        'bright_b_base_mean': [7, 8],
        'bright_b_base_range': {'min': 6, 'max': 9},
        'bright_b_goal': 6,
    }
    pre = PreAB.from_doc(doc)

    assert pre.a_range_original == util.Range(2, 5)
    assert pre.b_range_original == util.Range(6, 9)
    # No shared integer; a gap of one code pads a third of it, which the
    # device rounds back onto the B edge (6) for the wire.
    assert pre.overlap is False
    assert pre.b_goal == 6
