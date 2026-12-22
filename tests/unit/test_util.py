"""Unit tests for `typing_latency.util.util`."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import math
import pathlib

import numpy as np
import pytest

from typing_latency.util import copy_to_unique_path, rolling_mean


def test_copies_to_dest_when_free(tmp_path: pathlib.Path) -> None:
    """No existing dest — copies straight to the requested path."""
    src = tmp_path / 'src.png'
    src.write_bytes(b'A')
    dest = tmp_path / 'out.png'

    written = copy_to_unique_path(str(src), str(dest))

    assert written == dest
    assert dest.read_bytes() == b'A'


def test_first_collision_uses_suffix_1(tmp_path: pathlib.Path) -> None:
    """Dest exists — copies to `<stem>_1<ext>`."""
    src = tmp_path / 'src.png'
    src.write_bytes(b'B')
    dest = tmp_path / 'out.png'
    dest.write_bytes(b'existing')

    written = copy_to_unique_path(str(src), str(dest))

    assert written == tmp_path / 'out_1.png'
    assert written.read_bytes() == b'B'
    # Original dest must not be clobbered.
    assert dest.read_bytes() == b'existing'


def test_walks_past_taken_slots(tmp_path: pathlib.Path) -> None:
    """Dest plus `_1` and `_2` exist — copies to `_3`."""
    src = tmp_path / 'src.png'
    src.write_bytes(b'C')
    (tmp_path / 'out.png').write_bytes(b'orig')
    (tmp_path / 'out_1.png').write_bytes(b'one')
    (tmp_path / 'out_2.png').write_bytes(b'two')

    written = copy_to_unique_path(str(src), str(tmp_path / 'out.png'))

    assert written == tmp_path / 'out_3.png'
    assert written.read_bytes() == b'C'
    # No earlier slot got clobbered.
    assert (tmp_path / 'out.png').read_bytes() == b'orig'
    assert (tmp_path / 'out_1.png').read_bytes() == b'one'
    assert (tmp_path / 'out_2.png').read_bytes() == b'two'


def test_repeated_calls_stack_distinct_files(tmp_path: pathlib.Path) -> None:
    """Three calls in a row produce three distinct files."""
    src = tmp_path / 'src.png'
    src.write_bytes(b'D')
    dest = tmp_path / 'out.png'

    first = copy_to_unique_path(str(src), str(dest))
    second = copy_to_unique_path(str(src), str(dest))
    third = copy_to_unique_path(str(src), str(dest))

    assert first == dest
    assert second == tmp_path / 'out_1.png'
    assert third == tmp_path / 'out_2.png'


# Cases mirror the Examples block in `rolling_mean`'s docstring,
# so the docstring is the spec and these rows pin behavior to it.
@pytest.mark.parametrize(
    ('arr', 'expected'),
    [
        ([3, 3, 6, 6, 6, 6, 9], [3, 4, 5, 6, 6, 7, 8]),
        ([5], [5]),
        ([3, 9], [5, 7]),
        ([3, 6, 9], [4, 6, 8]),
        ([6, 3, 9, 12, 15], [5, 6, 8, 12, 14]),
        ([1, 2, 3], [4 / 3, 2, 8 / 3]),
        ([1, 2, 3, 4], [4 / 3, 2, 3, 11 / 3]),
    ],
)
def test_rolling_mean_matches_docstring(
    arr: list[int], expected: list[float]
) -> None:
    """Each row matches a worked example from the docstring."""
    result = rolling_mean(np.array(arr, dtype=np.int16))
    assert result.to_pylist() == pytest.approx(expected)


# The NaN rows of the same Examples block; a NaN comes back as null
N = math.nan


@pytest.mark.parametrize(
    ('arr', 'expected'),
    [
        ([N], [None]),
        ([3, 9, N, 6, 3], [5, 7, None, 5, 4]),
        ([N, 6, N, 3, 9], [None, 6, None, 5, 7]),
    ],
)
def test_rolling_mean_gap_as_end(
    arr: list[float], expected: list[float | None]
) -> None:
    """A NaN is null, and its neighbors take the end formula."""
    result = rolling_mean(np.array(arr, dtype=np.float32)).to_pylist()
    assert [r is None for r in result] == [e is None for e in expected]
    assert [r for r in result if r is not None] == pytest.approx(
        [e for e in expected if e is not None]
    )


def test_rolling_mean_empty_raises() -> None:
    """Empty array — the docstring promises a ValueError."""
    with pytest.raises(ValueError, match='at least one value'):
        rolling_mean(np.array([], dtype=np.int16))
