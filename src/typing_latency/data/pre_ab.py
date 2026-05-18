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
    """

    a_bright: pa.Table
    b_bright: pa.Table
    a_range_original: util.Range
    b_range_original: util.Range
    b_goal: int

    @classmethod
    def from_dict(cls, doc: Mapping[str, Any]) -> Self:
        """Create PreAB from dict with base samples of A and B brightness.

        The dict has lists 'a_base_brights' and 'b_base_brights' —
        raw int16 brightness samples. The goal line sits 2/3 of the
        way from A toward B. Table time_ms is the sample index.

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

        """
        # parse to np.array, grab min, max, convert to rolling, define cut line
        a_orig = np.array(doc['a_base_brights'], dtype=np.int16)
        b_orig = np.array(doc['b_base_brights'], dtype=np.int16)
        a_range = util.Range(a_orig.min(), a_orig.max())
        b_range = util.Range(b_orig.min(), b_orig.max())

        # B goal line 2/3 of way toward B from A
        if a_range.max <= b_range.min:
            # B is greater than A
            b_slack = int((b_range.min - a_range.max) / 3)
            b_goal = b_range.min - b_slack
        else:
            # B is less than A
            b_slack = int((a_range.min - b_range.max) / 3)
            b_goal = b_range.max + b_slack
        return cls(
            util.rolling_mean_with_times(a_orig),
            util.rolling_mean_with_times(b_orig),
            a_range,
            b_range,
            b_goal,
        )
