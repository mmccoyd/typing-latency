"""The monitor refresh rate selected, and the periods a test used and saw."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from collections.abc import Mapping
from dataclasses import dataclass
from typing import Any


@dataclass
class RefreshPeriods:
    """The monitor refresh rate selected, and the periods a test used and saw.

    Periods are in microseconds on the device clock.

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

    def add_start(self, doc: Mapping[str, Any]) -> None:
        """Store the rate and start period from the `start` message."""
        self.selected_hz = doc.get('monitor_rate_selected_hz')
        self.start_us = doc.get('monitor_period_start_us')

    def add_end(self, doc: Mapping[str, Any]) -> None:
        """Store the periods and the final period's source from `end`."""
        self.final_us = doc.get('monitor_period_final_us')
        self.final_source = doc.get('monitor_period_final_source')
        self.observed_us = doc.get('observed_refresh_period_us')
