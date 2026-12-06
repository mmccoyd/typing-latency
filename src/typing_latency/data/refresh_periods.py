"""The monitor refresh rate selected, and the periods a test used and saw."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from dataclasses import dataclass
from typing import Self

from .end import End
from .start import Start


@dataclass(frozen=True)
class RefreshPeriods:
    """The monitor refresh rate selected, and the periods a test used and saw.

    Periods are in microseconds on the device clock.

    Gathered from the `start` and `end` records.
    Each is `None` until its message arrives, or if its message lacks it.
    The final and observed periods wait for the `end` message,
    so a live graph has only the selected rate and the start period.
    """

    selected_hz: float | None = None
    """Monitor refresh rate the user selected."""
    start_us: float | None = None
    """Period the test started on: the selected rate's, or an earlier fit."""
    final_us: float | None = None
    """Period the last presses used."""
    final_source: str | None = None
    """Where `final_us` came from: `selected`, `earlier_fit`, or `fit`."""
    observed_us: float | None = None
    """Period of this test's final fit, `None` if it found no fit."""

    @classmethod
    def from_records(cls, start: Start, end: End | None) -> Self:
        """Create RefreshPeriods from the start and, once arrived, the end."""
        # Before the end message, only the start's rate and period
        if end is None:
            return cls(
                selected_hz=start.monitor_rate_selected_hz,
                start_us=start.monitor_period_start_us,
            )
        return cls(
            selected_hz=start.monitor_rate_selected_hz,
            start_us=start.monitor_period_start_us,
            final_us=end.monitor_period_final_us,
            final_source=end.monitor_period_final_source,
            observed_us=end.observed_refresh_period_us,
        )
