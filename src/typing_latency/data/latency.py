"""Latency summary statistics, plus all samples."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from typing import NamedTuple, Self

import numpy as np
import pyarrow as pa


class Latency(NamedTuple):
    """Latency summary statistics for the experiment, plus all samples.

    Table schema for latency:
    -   'latency': pa.int16
    """

    min: int
    median: int
    max: int
    latency: pa.Table

    @classmethod
    def from_list(cls, latencies: list[int]) -> Self:
        """Create Latency from a list of latency values."""
        lat_array = np.array(latencies, dtype=np.int16)
        return cls(
            int(lat_array.min()),
            int(np.median(lat_array)),
            int(lat_array.max()),
            pa.table({'latency': pa.array(lat_array, type=pa.int16())}),
        )
