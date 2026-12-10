"""Latency summary statistics, plus all samples."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from typing import NamedTuple, Self

import numpy as np
import pyarrow as pa


class Latency(NamedTuple):
    """Latency summary statistics for the experiment, plus all samples.

    Covers only the transitions that measured a latency.
    With none, the three statistics are None and the table is empty.

    Table schema for latency:
    -   'latency': pa.int16
    """

    min: int | None
    median: int | None
    max: int | None
    latency: pa.Table

    @classmethod
    def from_list(cls, latencies: list[int | None]) -> Self:
        """Create Latency from each transition's latency, None for none."""
        lat_array = np.array(
            [lat for lat in latencies if lat is not None], dtype=np.int16
        )
        table = pa.table({'latency': pa.array(lat_array, type=pa.int16())})
        # No statistics of an empty set
        if lat_array.size == 0:
            return cls(None, None, None, table)
        return cls(
            int(lat_array.min()),
            int(np.median(lat_array)),
            int(lat_array.max()),
            table,
        )
