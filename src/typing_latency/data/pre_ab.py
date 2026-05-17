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
        """Create PreAB from dict with base samples of A and B brightness."""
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
