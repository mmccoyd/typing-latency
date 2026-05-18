"""Pretest A and B brightness, range, and goal line for ab transition."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from collections.abc import Mapping
from typing import Any, NamedTuple, Self

import numpy as np
import pyarrow as pa

from typing_latency import util


class PreAB(NamedTuple):
    """Pretest A and B brightness, range, and goal line for ab transition.

    Tables a_bright and b_bright have brightness rolling means of three,
    with schema:
    -   'time_ms': pa.int16
    -   'bright': pa.float32

    Overlap between A and B shouldn't occur in full test runs,
    but can in runs aborted for lack of AB separation.
    As the input is integers, overlap means their original ranges include
    at least one shared value.
    This makes `b_goal` not very meaningful, as each range already includes at
    least an edge of the other.
    If present, overlap is flagged with overlap = true and a `b_goal` of None,
    with the rest of the result still calculated.
    """

    a_bright: pa.Table
    b_bright: pa.Table
    a_range_original: util.Range
    b_range_original: util.Range
    b_goal: int | None
    overlap: bool

    @classmethod
    def from_dict(cls, doc: Mapping[str, Any]) -> Self:
        """Create PreAB from dict with base samples of A and B brightness.

        The dict has lists 'a_base_brights' and 'b_base_brights' —
        raw int16 brightness samples. The goal line sits 2/3 of the
        way from A toward B. Table time_ms is the sample index.

        Overlap (A and B sharing at least one integer value) leaves
        `b_goal` as None and flags `overlap = True`; the rest is
        still calculated.

        Example:
            a_base_brights:    [9, 12, 15, 12, 9]
            b_base_brights:    [30, 33, 36, 33, 30]
            =>
            a_bright.bright:   [10, 12, 13, 12, 10]
            a_bright.time_ms:  [ 0,  1,  2,  3,  4]
            b_bright.bright:   [31, 33, 34, 33, 31]
            b_bright.time_ms:  [ 0,  1,  2,  3,  4]
            a_range_original:  Range(9, 15)
            b_range_original:  Range(30, 36)
            b_goal:            25
            overlap:           false

        """
        # parse to np.array, grab min, max, convert to rolling, define cut line
        a_orig = np.array(doc['a_base_brights'], dtype=np.int16)
        b_orig = np.array(doc['b_base_brights'], dtype=np.int16)
        a_range = util.Range(a_orig.min(), a_orig.max())
        b_range = util.Range(b_orig.min(), b_orig.max())

        # Overlap: ranges share at least one integer — no useful threshold.
        # Cast to Python bool; numpy comparisons return np.bool_.
        overlap = bool(
            a_range.max >= b_range.min and b_range.max >= a_range.min
        )
        b_goal: int | None
        if overlap:
            b_goal = None

        elif a_range.max < b_range.min:
            # B is greater than A; goal sits 2/3 of the way toward B.
            b_slack = int((b_range.min - a_range.max) / 3)
            b_goal = int(b_range.min - b_slack)

        else:
            # B is less than A; goal sits 2/3 of the way toward B.
            b_slack = int((a_range.min - b_range.max) / 3)
            b_goal = int(b_range.max + b_slack)

        return cls(
            util.rolling_mean_with_times(a_orig),
            util.rolling_mean_with_times(b_orig),
            a_range,
            b_range,
            b_goal,
            overlap,
        )
