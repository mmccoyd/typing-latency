"""Brightness vs time of each transition, per ms and per subsample."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import numpy as np
import pyarrow as pa
from numpy.typing import NDArray

from typing_latency import config, util

from .ab import Ab


class Brightness:
    """Brightness vs time of each transition, per ms and per subsample.

    Uses PyArrow's RecordBatch to more efficiently collect the batched
    ab data into one data frame.

    Every transition's per-ms means and MAD are kept.
    Subsamples, if sent, are kept only for the first
    `config.SUBSAMPLE_TRANSITIONS_PLOTTED` transitions.
    """

    def __init__(self, *, subsample_scale: int, subsamples_per_ms: int) -> None:
        """Initialize empty, with the subsample settings from `start`."""
        self._subsample_scale = subsample_scale
        self._subsamples_per_ms = subsamples_per_ms
        # Batched bright vs time with: series, time, brightness, and mad
        self._batches: list[pa.RecordBatch] = []
        # Subsample batch count and data (data only if transitions >= 1)
        self._subsample_transitions: int = 0
        self._subsample_batches: list[pa.RecordBatch] = []
        # Span of every sample time, None until the first transition
        self._time_range: util.Range | None = None

    def append(self, ab: Ab) -> None:
        """Store a transition's series, time, brightness, and mad.

        Brightness is from the per-ms means, not the medians,
        as under PWM or a mid-ms edge, the median snaps to one level.
        Smoothed by a rolling mean when `config.BRIGHTNESS_ROLLING_MEAN` is set.
        """
        # Parse to arrow, create RecordBatch, append to member batches list
        time_ms = pa.array(ab.bright_ms)

        # Brightness as float32, smoothed or not, with every other trace
        # A sample with no brightness is null in both
        bright = util.bright_trace(ab.bright_mean)
        mad = pa.array(ab.bright_mad, pa.int16(), from_pandas=True)

        series = pa.array([len(self._batches)] * len(time_ms), type=pa.int16())
        sub_interval = pa.array(
            [ab.subinterval] * len(time_ms), type=pa.int16()
        )

        # Build and append batch
        batch = pa.RecordBatch.from_arrays(
            [series, sub_interval, time_ms, bright, mad],
            ['series', 'sub_interval', 'time_ms', 'bright', 'mad'],
        )
        self._batches.append(batch)
        # Widen the time span; bright_ms always has an entry
        lo, hi = int(ab.bright_ms.min()), int(ab.bright_ms.max())
        if self._time_range is not None:
            lo = min(lo, self._time_range.min)
            hi = max(hi, self._time_range.max)
        self._time_range = util.Range(lo, hi)
        # Update subsamples, if sent, up to number to plot
        if ab.bright_subsample_mean is not None:
            self._subsample_transitions += 1
            if (
                len(self._subsample_batches)
                < config.SUBSAMPLE_TRANSITIONS_PLOTTED
            ):
                self._subsample_batches.append(
                    self._subsample_batch(ab, ab.bright_subsample_mean)
                )

    def _subsample_batch(
        self, ab: Ab, subs: NDArray[np.float32]
    ) -> pa.RecordBatch:
        """Return transition's subsamples, in float ADC codes, with their times.

        Subsample k of ms m is centered at m - 0.5 + (k + 0.5) / per_ms ms,
        as each ms's window is centered on its time.
        Raises ValueError when the count isn't a whole set per ms.
        """
        per_ms = self._subsamples_per_ms
        n_ms = len(ab.bright_ms)
        if len(subs) != per_ms * n_ms:
            msg = (
                f'ab id {ab.id}: {len(subs)} subsamples for '
                f'{n_ms} ms at {per_ms} per ms'
            )
            raise ValueError(msg)

        # Each ms's start, then each subsample's center within it
        ms_start = np.repeat(ab.bright_ms.astype(np.float32), per_ms) - 0.5
        k = np.tile(np.arange(per_ms, dtype=np.float32), n_ms)
        times = ms_start + (k + 0.5) / per_ms

        # Units as fractions, so the axis matches the ranges and MAD
        bright = subs / self._subsample_scale

        # The series id the means' batch just took, for matching
        series_id = len(self._batches) - 1
        n = len(subs)
        return pa.RecordBatch.from_arrays(
            [
                pa.array([series_id] * n, type=pa.int16()),
                pa.array([ab.subinterval] * n, type=pa.int16()),
                pa.array(times, type=pa.float32()),
                pa.array(bright, type=pa.float32()),
            ],
            ['series', 'sub_interval', 'time_ms', 'bright'],
        )

    ###
    # Counts

    @property
    def transitions(self) -> int:
        """Number of transitions recorded."""
        return len(self._batches)

    @property
    def time_range(self) -> util.Range | None:
        """Earliest and latest sample time in ms, None with no transitions."""
        return self._time_range

    @property
    def has_subsamples(self) -> bool:
        """Whether the run sent subsamples to plot."""
        return bool(self._subsample_batches)

    @property
    def subsamples_plotted(self) -> int:
        """Number of transitions whose subsamples are kept to plot."""
        return len(self._subsample_batches)

    @property
    def subsamples_sent(self) -> int:
        """Number of transitions that sent subsamples."""
        return self._subsample_transitions

    ###
    # Tables

    def table(self) -> pa.Table:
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

    def subsample_table(self) -> pa.Table:
        """Return table of the plotted transitions' subsamples vs time.

        Table schema:
        - time_ms: float32, each subsample's center
        - bright: float32, in codes, with the subsample's fraction kept
        - series: int16
        - sub_interval: int16
        """
        return pa.Table.from_batches(self._subsample_batches).select(
            ['time_ms', 'bright', 'series', 'sub_interval']
        )

    def mad_table(self) -> pa.Table:
        """Return table of mad vs time.

        Table schema:
        - time_ms: int16
        - mad: int16
        - series: int16

        If got subsamples, the MAD table is limited to the transitions to plot.
        """
        batches = self._batches
        if self.has_subsamples:
            batches = batches[: len(self._subsample_batches)]
        return pa.Table.from_batches(batches).select(  # perf: duplicate work
            ['time_ms', 'mad', 'series']
        )
