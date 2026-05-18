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
    # Gap 15 (A.min - B.max). Goal slack 5 above B.max: 15 + 5 = 20.
    assert pre.b_goal == 20

    a_table = pre.a_bright.to_pydict()
    assert a_table['time_ms'] == [0, 1, 2, 3, 4]
    assert a_table['bright'] == pytest.approx([31, 33, 34, 33, 31])

    b_table = pre.b_bright.to_pydict()
    assert b_table['time_ms'] == [0, 1, 2, 3, 4]
    assert b_table['bright'] == pytest.approx([10, 12, 13, 12, 10])
