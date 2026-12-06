"""The `end` message as a record: the refresh periods the test ended with."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from collections.abc import Mapping
from dataclasses import dataclass
from typing import Any, Self


@dataclass(frozen=True)
class End:
    """What a test's `end` message reported, after the last AB transition.

    Holds only the fields the host graphs.
    Periods are in microseconds on the device clock.
    Each is `None` if the message lacks it.
    """

    monitor_period_final_us: float | None
    """Period the last presses used."""
    monitor_period_final_source: str | None
    """Where the final period came from: `selected`, `earlier_fit`, or `fit`."""
    observed_refresh_period_us: float | None
    """Period of this test's final fit, `None` if it found no fit."""

    @classmethod
    def from_doc(cls, doc: Mapping[str, Any]) -> Self:
        """Create End from an `end` doc."""
        return cls(
            monitor_period_final_us=doc.get('monitor_period_final_us'),
            monitor_period_final_source=doc.get('monitor_period_final_source'),
            observed_refresh_period_us=doc.get('observed_refresh_period_us'),
        )
