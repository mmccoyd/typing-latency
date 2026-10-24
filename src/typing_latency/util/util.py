"""General utility functions."""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-Identifier: MIT
import io
import pathlib
import shutil
from typing import NamedTuple

import numpy as np
import pyarrow as pa
from numpy.typing import NDArray

from typing_latency import config


class Range(NamedTuple):
    """Minimum and maximum of some data."""

    min: int
    max: int


def bright_trace(arr: NDArray[np.int16]) -> pa.Array[pa.FloatScalar]:
    """Return the brightness trace to plot, as float32 for Altair.

    The one smoothing choice for every trace: rolled by three when
    `config.BRIGHTNESS_ROLLING_MEAN` is set, else the per-ms means as
    sent, each already an average over its millisecond.
    """
    if config.BRIGHTNESS_ROLLING_MEAN:
        return rolling_mean(arr)
    return pa.array(arr.astype(np.float32), type=pa.float32())


def bright_with_times(arr: NDArray[np.int16]) -> pa.Table:
    """Return Table of the brightness trace, with times of 0 to n-1.

    Table schema, using float32 for Altair compatibility:
    -   'time_ms': pa.int16
    -   'bright': pa.float32
    """
    return pa.table(
        {
            'time_ms': pa.array(range(len(arr)), type=pa.int16()),
            'bright': bright_trace(arr),
        }
    )


def rolling_mean(arr: NDArray[np.int16]) -> pa.Array[pa.FloatScalar]:
    """Return rolling mean of three. With ends 2/3 of self + 1/3 of neighbor.

    Array of one returns itself as float. Array of zero raises ValueError.

    Examples:
        [3, 3, 6, 6, 6, 6, 9] -> [3, 4, 5, 6, 6, 7, 8]
        []                    -> raises ValueError
        [5]                   -> [5]
        [3, 9]                -> [5, 7]
        [3, 6, 9]             -> [4, 6, 8]
        [6, 3, 9, 12, 15]     -> [5, 6, 8, 12, 14]
        [1, 2, 3]             -> [4/3, 2, 8/3]
        [1, 2, 3, 4]          -> [4/3, 2, 3, 11/3]

    """
    if len(arr) == 0:
        msg = 'Array must have at least one value for rolling mean.'
        raise ValueError(msg)
    # Length 1: no neighbors to average with; pass through as float.
    if len(arr) == 1:
        return pa.array(arr.astype(np.float32), type=pa.float32())
    # Both endpoints take the 2/3-self + 1/3-neighbor end formula.
    # At length 2, both elements are ends and there is no interior.
    res = np.empty(len(arr), dtype=np.float32)
    res[0] = (2 * arr[0] + arr[1]) / 3
    res[-1] = (2 * arr[-1] + arr[-2]) / 3
    # Interior (len >= 3): strict centered 3-window mean. 'valid'
    # gives len(arr) - 2 outputs — the count of fitting windows.
    if len(arr) > 2:
        res[1:-1] = np.convolve(arr, np.ones(3), 'valid') / 3.0
    return pa.array(res, type=pa.float32())


def new_log_and_close_old(
    log: io.TextIOWrapper | None, file_stem: str
) -> io.TextIOWrapper:
    """Open new log, after closing any old log."""
    if log is not None:
        log.close()
    return pathlib.Path(file_stem + '.json').open('w', encoding='utf-8')


def close_log(log: io.TextIOWrapper | None) -> None:
    """Close any existing log."""
    if log is not None:
        log.close()


def copy_to_unique_path(src_path: str, dest_path: str) -> pathlib.Path:
    """Copy src to dest, appending _1, _2, ... if dest is taken.

    Returns the path actually written. The numeric suffix grows until
    a free slot is found, so repeated calls never clobber an earlier
    copy.
    """
    src = pathlib.Path(src_path)
    dest = pathlib.Path(dest_path)
    # Fast path: nothing at dest, copy straight there.
    if not dest.exists():
        shutil.copy(src, dest)
        return dest
    # Walk dest_1, dest_2, ... until a free name appears.
    parent = dest.parent
    stem = dest.stem
    suffix = dest.suffix
    n = 1
    while True:
        candidate = parent / f'{stem}_{n}{suffix}'
        if not candidate.exists():
            shutil.copy(src, candidate)
            return candidate
        n += 1
