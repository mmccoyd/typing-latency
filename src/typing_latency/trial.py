"""The data needed to graph a one typing latency test.

Holds meta data, latency, and brightness for several timed A to B transitions.
Parses each provided document into the `data` records and series,
which the graphs read.
"""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-Identifier: MIT

import logging
from collections.abc import Mapping
from typing import Any

from typing_latency import data

logger = logging.getLogger(__name__)


class Trial:
    """Processing and data for a series of AB transitions.

    Each message's record is an attribute, as are the series the `ab`
    messages add to.
    """

    def __init__(self) -> None:
        """Initialize empty."""
        # User and host data, all None until the pre_start message
        self.pre_start: data.PreStart = data.PreStart()
        # Device start data, None until the start message
        self.start: data.Start | None = None
        # Brightness vs time of each transition, None until the start message
        # as it needs the start's subsample settings
        self.brightness: data.Brightness | None = None
        # Latency of each transition, None where it measured none
        self.latencies: list[int | None] = []
        # Queuing times of each transition
        self.hid_times: data.HidTimes = data.HidTimes()
        # Refresh periods the test ended with, None until the end message
        self.end: data.End | None = None
        # CPU percent during trial, None until the post_end message
        self.post_end: data.PostEnd | None = None

    def add_pre_start(self, doc: Mapping[str, Any]) -> None:
        """Store user and host data."""
        self.pre_start = data.PreStart.from_doc(doc)

    def add_start(self, doc: Mapping[str, Any]) -> None:
        """Store pattern, refresh, pre AB, subsample settings and goal."""
        self.start = data.Start.from_doc(doc)
        self.brightness = data.Brightness(
            subsample_scale=self.start.subsample_scale,
            subsamples_per_ms=self.start.subsamples_per_ms,
        )

    def add_ab(self, doc: Mapping[str, Any]) -> None:
        """Store a transition's brightness, latency, and HID times.

        Warns and drops the doc if no start message came first.
        """
        if self.brightness is None:
            logger.warning('Received ab document but no start document.')
            return
        ab = data.Ab.from_doc(doc)
        self.brightness.append(ab)
        self.latencies.append(ab.latency_ms)
        self.hid_times.append(ab)

    def add_end(self, doc: Mapping[str, Any]) -> None:
        """Store the refresh periods the test ended with."""
        self.end = data.End.from_doc(doc)

    def add_post_end(self, doc: Mapping[str, Any]) -> None:
        """Store CPU percent during trial."""
        self.post_end = data.PostEnd.from_doc(doc)
