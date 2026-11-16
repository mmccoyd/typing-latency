"""The data needed to graph a one typing latency test.

Holds meta data, latency, and brightness for several timed A to B transitions.
Collects and summarizes data from provided documents and provides accessors
for graph creation.

Uses PyArrow's RecordBatch to more efficiently collect the batched
ab document data into one data frame.
"""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-Identifier: MIT

from collections.abc import Mapping
from typing import Any

import numpy as np
import pyarrow as pa

from typing_latency import context, data, util


class Trial:
    """Processing and data for a series of AB transitions."""

    def __init__(self) -> None:
        """Initialize empty."""
        # User and host data
        self._context_static: context.HostStatic | None = None
        self._context_user: context.User | None = None
        self._context_dynamic: context.HostDynamic | None = None
        # Device start data
        self._pattern: str = ''
        self._tester_board: str = ''
        # Monitor refresh rate selected and periods, from start and end
        self._refresh_periods: data.RefreshPeriods = data.RefreshPeriods()
        # Pretest A and B brightness, empty until the start message
        self._pre_ab: data.PreAB = data.PreAB.from_dict(
            {
                'bright_a_base_mean': [0],
                'bright_a_base_range': {'min': 0, 'max': 0},
                'bright_b_base_mean': [0],
                'bright_b_base_range': {'min': 0, 'max': 0},
            }
        )
        # Batched bright vs time with: series, time, brightness, and mad
        self._batches: list[pa.RecordBatch] = []
        self._max_ms: int = 0
        # Latencies
        self._latencies: list[int] = []
        # Queuing times
        self._hid_times: data.HidTimes = data.HidTimes()
        # CPU percent during trial
        self._cpu_percent_during: float | None = None

    def add_pre_start(self, doc: Mapping[str, Any]) -> None:
        """Store user and host data."""
        if 'host_static' in doc:
            self._context_static = doc['host_static']
        if 'user_input' in doc:
            self._context_user = doc['user_input']
        if 'host_dynamic' in doc:
            self._context_dynamic = doc['host_dynamic']

    def add_start(self, doc: Mapping[str, Any]) -> None:
        """Store pattern name, refresh rate, and pre a and b brightness."""
        self._pattern = doc['pattern']
        self._tester_board = doc.get('tester_board', '')
        self._refresh_periods.add_start(doc)
        self._pre_ab = data.PreAB.from_dict(doc)

    def add_ab(self, doc: Mapping[str, Any]) -> None:
        """Store series, time, brightness, mad, and latency.

        Brightness is from the per-ms means, not the medians: under PWM or
        a mid-ms edge, the median snaps to one level. Smoothed by a rolling
        mean when `config.BRIGHTNESS_ROLLING_MEAN` is set.
        """
        # Parse to arrow, create RecordBatch, append to member batches list
        # Parse input
        times_ms_np = np.array(doc['bright_ms'], dtype=np.int16)
        time_ms = pa.array(times_ms_np)

        # Brightness as float32, smoothed or not with every other trace
        means = np.array(doc['bright_mean'], dtype=np.int16)
        bright = util.bright_trace(means)
        mad = pa.array(np.array(doc['bright_mad'], dtype=np.int16), pa.int16())

        series = pa.array([len(self._batches)] * len(time_ms), type=pa.int16())
        sub_interval = pa.array(
            [doc['sub_interval']] * len(time_ms), type=pa.int16()
        )

        # Build and append batch
        batch = pa.RecordBatch.from_arrays(
            [series, sub_interval, time_ms, bright, mad],
            ['series', 'sub_interval', 'time_ms', 'bright', 'mad'],
        )
        # Update self
        self._batches.append(batch)
        # Update max time
        self._max_ms = max(self._max_ms, int(times_ms_np.max()))
        # Append latency
        self._latencies.append(doc['latency_ms'])
        # Append HID queuing times
        self._hid_times.append(doc)

    def add_end(self, doc: Mapping[str, Any]) -> None:
        """Store the refresh periods the test ended with."""
        self._refresh_periods.add_end(doc)

    def add_post_end(self, doc: Mapping[str, Any]) -> None:
        """Store CPU percent during trial."""
        self._cpu_percent_during = doc.get('cpu_percent_during')

    ###
    # Accessors

    def get_context_user(self) -> context.User | None:
        """Return user context."""
        return self._context_user

    def get_context_static(self) -> context.HostStatic | None:
        """Return host static context."""
        return self._context_static

    def get_context_dynamic(self) -> context.HostDynamic | None:
        """Return host dynamic context."""
        return self._context_dynamic

    def get_pattern(self) -> str:
        """Return pattern name."""
        return self._pattern

    def get_tester_board(self) -> str:
        """Return tester board name."""
        return self._tester_board

    def get_pre_ab(self) -> data.PreAB:
        """Return PreAB tuple of pre trial brightness."""
        return self._pre_ab

    def get_bright_table(self) -> pa.Table:
        """Return table of brightness vs time within each series.

        Table schema:
        - time_ms: int16
        - bright: float32
        - series: int16
        - sub_interval: int16
        """
        return pa.Table.from_batches(self._batches).select(
            ['time_ms', 'bright', 'series', 'sub_interval']
        )

    def get_mad(self) -> pa.Table:
        """Return table of mad vs time.

        Table schema:
        - time_ms: int16
        - mad: int16
        - series: int16
        """
        return pa.Table.from_batches(  # perf: duplicate work
            self._batches
        ).select(['time_ms', 'mad', 'series'])

    def get_latency(self) -> data.Latency:
        """Return Latency tuple with latency details and summary statistics."""
        return data.Latency.from_list(self._latencies)

    def get_trials_count(self) -> int:
        """Return number of ab trials recorded."""
        return len(self._batches)

    def get_hid_times(self) -> pa.Table:
        """Return HID queuing times relative to first transitions press."""
        return self._hid_times.as_table()

    def get_cpu_percent_during(self) -> float | None:
        """Return CPU percent during trial."""
        return self._cpu_percent_during

    def get_refresh_periods(self) -> data.RefreshPeriods:
        """Return the monitor refresh rate selected and the periods."""
        return self._refresh_periods
