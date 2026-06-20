"""Unit tests for `typing_latency.data.pre_ab`."""

import pytest

from typing_latency import util
from typing_latency.data.pre_ab import PreAB


def test_from_dict_a_less_than_b() -> None:
    """Docstring example: A below B; b_goal comes from the device."""
    doc = {
        'a_base_brights': [9, 12, 15, 12, 9],
        'b_base_brights': [30, 33, 36, 33, 30],
        'b_goal': 26,
    }
    pre = PreAB.from_dict(doc)

    assert pre.a_range_original == util.Range(9, 15)
    assert pre.b_range_original == util.Range(30, 36)
    assert pre.overlap is False
    # Taken verbatim from the device, not re-derived (the old host formula
    # would have given 25 for this gap).
    assert pre.b_goal == 26

    a_table = pre.a_bright.to_pydict()
    assert a_table['time_ms'] == [0, 1, 2, 3, 4]
    assert a_table['bright'] == pytest.approx([10, 12, 13, 12, 10])

    b_table = pre.b_bright.to_pydict()
    assert b_table['time_ms'] == [0, 1, 2, 3, 4]
    assert b_table['bright'] == pytest.approx([31, 33, 34, 33, 31])


def test_from_dict_a_greater_than_b() -> None:
    """Flipped: A above B; b_goal still comes from the device."""
    doc = {
        'a_base_brights': [30, 33, 36, 33, 30],
        'b_base_brights': [9, 12, 15, 12, 9],
        'b_goal': 19,
    }
    pre = PreAB.from_dict(doc)

    assert pre.a_range_original == util.Range(30, 36)
    assert pre.b_range_original == util.Range(9, 15)
    assert pre.overlap is False
    # Taken verbatim from the device (the old host formula would have
    # given 20 for this gap).
    assert pre.b_goal == 19

    a_table = pre.a_bright.to_pydict()
    assert a_table['time_ms'] == [0, 1, 2, 3, 4]
    assert a_table['bright'] == pytest.approx([31, 33, 34, 33, 31])

    b_table = pre.b_bright.to_pydict()
    assert b_table['time_ms'] == [0, 1, 2, 3, 4]
    assert b_table['bright'] == pytest.approx([10, 12, 13, 12, 10])


def test_from_dict_overlap_full() -> None:
    """A and B ranges intersect across many values — overlap, no goal."""
    doc = {
        'a_base_brights': [9, 12, 15, 18, 21],
        'b_base_brights': [15, 18, 21, 24, 27],
        'b_goal': 18,
    }
    pre = PreAB.from_dict(doc)

    assert pre.a_range_original == util.Range(9, 21)
    assert pre.b_range_original == util.Range(15, 27)
    # Ranges share the integers 15-21.
    assert pre.overlap is True
    # Overlap drops the line even though the device sent a b_goal.
    assert pre.b_goal is None

    # Rolling means still calculated.
    a_table = pre.a_bright.to_pydict()
    assert a_table['time_ms'] == [0, 1, 2, 3, 4]
    assert a_table['bright'] == pytest.approx([10, 12, 15, 18, 20])

    b_table = pre.b_bright.to_pydict()
    assert b_table['time_ms'] == [0, 1, 2, 3, 4]
    assert b_table['bright'] == pytest.approx([16, 18, 21, 24, 26])


def test_from_dict_overlap_shared_endpoint() -> None:
    """A.max == B.min — shared integer counts as overlap."""
    doc = {
        'a_base_brights': [9, 12, 15, 12, 9],
        'b_base_brights': [15, 18, 21, 18, 15],
        'b_goal': 15,
    }
    pre = PreAB.from_dict(doc)

    assert pre.a_range_original == util.Range(9, 15)
    assert pre.b_range_original == util.Range(15, 21)
    # Single shared integer (15) is still overlap.
    assert pre.overlap is True
    # Overlap drops the line even though the device sent a b_goal.
    assert pre.b_goal is None

    a_table = pre.a_bright.to_pydict()
    assert a_table['time_ms'] == [0, 1, 2, 3, 4]
    assert a_table['bright'] == pytest.approx([10, 12, 13, 12, 10])

    b_table = pre.b_bright.to_pydict()
    assert b_table['time_ms'] == [0, 1, 2, 3, 4]
    assert b_table['bright'] == pytest.approx([16, 18, 19, 18, 16])


def test_from_dict_touching() -> None:
    """A.max + 1 == B.min — adjacent integers, no overlap; goal at B.min."""
    doc = {
        'a_base_brights': [2, 5],
        'b_base_brights': [6, 9],
        'b_goal': 6,
    }
    pre = PreAB.from_dict(doc)

    assert pre.a_range_original == util.Range(2, 5)
    assert pre.b_range_original == util.Range(6, 9)
    # No shared integer, but a gap of 1 floors the device's padding to 0,
    # so its b_goal sits on the B edge (6).
    assert pre.overlap is False
    assert pre.b_goal == 6

    a_table = pre.a_bright.to_pydict()
    assert a_table['time_ms'] == [0, 1]
    assert a_table['bright'] == pytest.approx([3, 4])

    b_table = pre.b_bright.to_pydict()
    assert b_table['time_ms'] == [0, 1]
    assert b_table['bright'] == pytest.approx([7, 8])
