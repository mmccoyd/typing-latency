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

    Tables a_bright and b_bright hold the per-ms brightness means,
    smoothed or not by the one rolling-mean toggle the AB traces use,
    null where a sample has no brightness, with schema:
    -   'time_ms': pa.int16
    -   'bright': pa.float32

    The ranges are the device's, the span of the subsamples its crossing
    wait compares against, so they sit a little wider than the dots,
    which average 20 subsamples each.
    A range is None when its baseline has no brightness at all.

    Overlap between A and B shouldn't occur in full test runs,
    but can in runs aborted for lack of AB separation.
    As the input is integers, overlap means their original ranges include
    at least one shared value.
    This makes `b_goal` not very meaningful, as each range already includes at
    least an edge of the other.
    If present, overlap is flagged with overlap = true and a `b_goal` of None,
    with the rest of the result still calculated.
    The device sends a null goal on overlap, and on a missing range,
    so the flag is the host's own check of the same rule.
    """

    a_bright: pa.Table
    b_bright: pa.Table
    a_range_original: util.Range | None
    b_range_original: util.Range | None
    b_goal: int | None
    overlap: bool
    bright_fail_reason: str | None
    """Why some baseline brightness is missing, or None if none failed."""
    goal_fail_reason: str | None
    """Why the device advises against timing, or None if it doesn't."""

    @classmethod
    def from_doc(cls, doc: Mapping[str, Any]) -> Self:
        """Create PreAB from a start doc's A and B brightness data.

        The doc has lists 'bright_a_base_mean' and 'bright_b_base_mean', the
        per-ms brightness means in whole codes, null for none;
        'bright_a_base_range' and 'bright_b_base_range', each state's range
        as the device measured it, null for none;
        and 'bright_b_goal', the brightness threshold the device measured
        latency against, null when it placed none. Ranges and goal are taken
        from the device, not re-derived here, so the bars and line match
        what latency was measured against. Table time_ms is the sample index.

        Overlap (A and B sharing at least one integer value) leaves
        `b_goal` as None and flags `overlap = True`; the rest is
        still calculated. A missing range isn't an overlap.

        Example, with `config.BRIGHTNESS_ROLLING_MEAN` off:
            bright_a_base_mean:   [9, 12, 15, 12, 9]
            bright_a_base_range:  {'min': 8, 'max': 16}
            bright_b_base_mean:   [30, 33, 36, 33, 30]
            bright_b_base_range:  {'min': 29, 'max': 37}
            bright_b_goal:        25
            =>
            a_bright.bright:   [ 9, 12, 15, 12,  9]
            a_bright.time_ms:  [ 0,  1,  2,  3,  4]
            b_bright.bright:   [30, 33, 36, 33, 30]
            b_bright.time_ms:  [ 0,  1,  2,  3,  4]
            a_range_original:  Range(8, 16)
            b_range_original:  Range(29, 37)
            b_goal:            25
            overlap:           false

        With the toggle on, a_bright.bright is [10, 12, 13, 12, 10] and
        b_bright.bright [31, 33, 34, 33, 31], rolled by three.

        """
        # The dots: the per-ms means, under the same smoothing as the traces;
        # float, as numpy reads a null there as NaN
        a_orig = np.array(doc['bright_a_base_mean'], dtype=np.float32)
        b_orig = np.array(doc['bright_b_base_mean'], dtype=np.float32)
        # The bars: the device's ranges, which span its subsamples
        a_range = _range_or_none(doc['bright_a_base_range'])
        b_range = _range_or_none(doc['bright_b_base_range'])

        # Overlap: ranges share at least one integer — no useful threshold.
        overlap = (
            a_range is not None
            and b_range is not None
            and a_range.max >= b_range.min
            and b_range.max >= a_range.min
        )
        # The device measured latency against its goal and sends it, so use
        # that value verbatim. Overlap (an aborted run) has no meaningful
        # threshold, so drop the line.
        goal = doc['bright_b_goal']
        b_goal = None if overlap or goal is None else int(goal)

        return cls(
            util.bright_with_times(a_orig),
            util.bright_with_times(b_orig),
            a_range,
            b_range,
            b_goal,
            overlap,
            bright_fail_reason=doc.get('bright_fail_reason'),
            goal_fail_reason=doc.get('goal_fail_reason'),
        )


def _range_or_none(doc_range: Mapping[str, Any] | None) -> util.Range | None:
    """Return a doc's `{min, max}` range as a Range, None for a null one."""
    if doc_range is None:
        return None
    return util.Range(int(doc_range['min']), int(doc_range['max']))
