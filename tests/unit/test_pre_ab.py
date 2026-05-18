"""Unit tests for `typing_latency.data.pre_ab`."""

import pytest

from typing_latency import util
from typing_latency.data.pre_ab import PreAB


def test_from_dict_a_less_than_b() -> None:
    """Docstring example: A below B; goal sits 2/3 from A toward B."""
    doc = {
        'a_base_brights': [9, 12, 15, 12, 9],
        'b_base_brights': [30, 33, 36, 33, 30],
    }
    pre = PreAB.from_dict(doc)

    assert pre.a_range_original == util.Range(9, 15)
    assert pre.b_range_original == util.Range(30, 36)
    assert pre.overlap is False
    # Gap 15 (B.min - A.max). Goal slack 5 below B.min: 30 - 5 = 25.
    assert pre.b_goal == 25

    a_table = pre.a_bright.to_pydict()
    assert a_table['time_ms'] == [0, 1, 2, 3, 4]
    assert a_table['bright'] == pytest.approx([10, 12, 13, 12, 10])

    b_table = pre.b_bright.to_pydict()
    assert b_table['time_ms'] == [0, 1, 2, 3, 4]
    assert b_table['bright'] == pytest.approx([31, 33, 34, 33, 31])


def test_from_dict_a_greater_than_b() -> None:
    """Flipped: A above B; goal sits 2/3 from A down toward B."""
    doc = {
        'a_base_brights': [30, 33, 36, 33, 30],
        'b_base_brights': [9, 12, 15, 12, 9],
    }
    pre = PreAB.from_dict(doc)

    assert pre.a_range_original == util.Range(30, 36)
    assert pre.b_range_original == util.Range(9, 15)
    assert pre.overlap is False
    # Gap 15 (A.min - B.max). Goal slack 5 above B.max: 15 + 5 = 20.
    assert pre.b_goal == 20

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
    }
    pre = PreAB.from_dict(doc)

    assert pre.a_range_original == util.Range(9, 21)
    assert pre.b_range_original == util.Range(15, 27)
    # Ranges share the integers 15-21.
    assert pre.overlap is True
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
    }
    pre = PreAB.from_dict(doc)

    assert pre.a_range_original == util.Range(9, 15)
    assert pre.b_range_original == util.Range(15, 21)
    # Single shared integer (15) is still overlap.
    assert pre.overlap is True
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
    }
    pre = PreAB.from_dict(doc)

    assert pre.a_range_original == util.Range(2, 5)
    assert pre.b_range_original == util.Range(6, 9)
    # No shared integer; gap of 1, slack int(1/3) = 0, goal sits at B.min.
    assert pre.overlap is False
    assert pre.b_goal == 6

    a_table = pre.a_bright.to_pydict()
    assert a_table['time_ms'] == [0, 1]
    assert a_table['bright'] == pytest.approx([3, 4])

    b_table = pre.b_bright.to_pydict()
    assert b_table['time_ms'] == [0, 1]
    assert b_table['bright'] == pytest.approx([7, 8])
