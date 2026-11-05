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
    The periods wait for the `end` message,
    so a live graph has only the selected rate.
    """

    selected_hz: float | None = None
    """Monitor refresh rate the user selected."""
    final_us: float | None = None
    """Period the last presses used."""
    observed_us: float | None = None
    """Period of this test's final fit, `None` if it found no fit."""

    def add_start(self, doc: Mapping[str, Any]) -> None:
        """Store the rate from the `start` message."""
        self.selected_hz = doc.get('monitor_rate_selected_hz')

    def add_end(self, doc: Mapping[str, Any]) -> None:
        """Store the periods from the `end` message."""
        self.final_us = doc.get('monitor_period_final_us')
        self.observed_us = doc.get('observed_refresh_period_us')
