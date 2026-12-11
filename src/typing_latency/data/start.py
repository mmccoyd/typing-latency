"""The `start` message as a record: pattern, board, pretest AB, subsamples."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from collections.abc import Mapping
from dataclasses import dataclass
from typing import Any, Self

from .pre_ab import PreAB


@dataclass(frozen=True)
class Start:
    """What a test's `start` message set, before any AB transition.

    Subsample settings and the exact goal are always present,
    whether or not the run goes on to send subsamples.
    """

    pattern: str
    """Name of the typed pattern."""
    tester_board: str
    """Name of the tester board, empty if not sent."""
    pre_ab: PreAB
    """Pretest A and B brightness, ranges, and goal."""
    subsample_scale: int
    """Subsample units per ADC code."""
    subsamples_per_ms: int
    """Subsamples in each ms."""
    b_goal_subsample: int | None
    """The B goal exactly as the device compared it, in subsample units.

    None when the device placed no goal."""
    monitor_rate_selected_hz: float | None
    """Monitor refresh rate the user selected, `None` if not sent."""
    monitor_period_start_us: float | None
    """Period the test started on, in microseconds, `None` if not sent.

    The selected rate's, or an earlier fit."""

    @classmethod
    def from_doc(cls, doc: Mapping[str, Any]) -> Self:
        """Create Start from a `start` doc."""
        goal_subsample = doc['bright_b_goal_subsample']
        return cls(
            pattern=doc['pattern'],
            tester_board=doc.get('tester_board', ''),
            pre_ab=PreAB.from_doc(doc),
            # The subsample unit and count, and the goal exactly in that unit
            subsample_scale=int(doc['subsample_scale']),
            subsamples_per_ms=int(doc['subsamples_per_ms']),
            b_goal_subsample=(
                None if goal_subsample is None else int(goal_subsample)
            ),
            # The refresh rate selected and the period the presses start on
            monitor_rate_selected_hz=doc.get('monitor_rate_selected_hz'),
            monitor_period_start_us=doc.get('monitor_period_start_us'),
        )

    @property
    def b_goal_exact(self) -> float | None:
        """Return the B goal exactly as the device compared it, in codes.

        None when there's no goal, as for `PreAB.b_goal`.
        """
        if self.pre_ab.b_goal is None or self.b_goal_subsample is None:
            return None
        return self.b_goal_subsample / self.subsample_scale
