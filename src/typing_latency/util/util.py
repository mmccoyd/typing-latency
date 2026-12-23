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


type BrightArray = NDArray[np.int16] | NDArray[np.float32]
"""Per-ms brightness: int where none is missing, or float with NaN for none."""


def bright_trace(arr: BrightArray) -> pa.Array[pa.FloatScalar]:
    """Return the brightness trace to plot, as float32 for Altair.

    The one smoothing choice for every trace: rolled by three when
    `config.BRIGHTNESS_ROLLING_MEAN` is set, else the per-ms means as
    sent, each already an average over its millisecond.
    A NaN, a sample with no brightness, is null in the trace,
    so the line breaks there.
    """
    if config.BRIGHTNESS_ROLLING_MEAN:
        return rolling_mean(arr)
    return pa.array(arr.astype(np.float32), type=pa.float32(), from_pandas=True)


def bright_with_times(arr: BrightArray) -> pa.Table:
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


def rolling_mean(arr: BrightArray) -> pa.Array[pa.FloatScalar]:
    """Return rolling mean of three, a missing neighbor counting as self.

    A neighbor is missing past either end or where it's NaN,
    so a value beside one is 2/3 of self + 1/3 of its other neighbor,
    and a value with neither is itself.
    A NaN stays NaN, as null in the result.
    Array of zero raises ValueError.

    Examples, with N for NaN:
        [3, 3, 6, 6, 6, 6, 9] -> [3, 4, 5, 6, 6, 7, 8]
        []                    -> raises ValueError
        [5]                   -> [5]
        [3, 9]                -> [5, 7]
        [3, 6, 9]             -> [4, 6, 8]
        [6, 3, 9, 12, 15]     -> [5, 6, 8, 12, 14]
        [1, 2, 3]             -> [4/3, 2, 8/3]
        [1, 2, 3, 4]          -> [4/3, 2, 3, 11/3]
        [N]                   -> [N]
        [3, 9, N, 6, 3]       -> [5, 7, N, 5, 4]
        [N, 6, N, 3, 9]       -> [N, 6, N, 5, 7]

    """
    if len(arr) == 0:
        msg = 'Array must have at least one value for rolling mean.'
        raise ValueError(msg)
    mid = arr.astype(np.float32)
    # Each value's neighbors, NaN past the ends
    nan = np.array([np.nan], dtype=np.float32)
    left = np.concatenate((nan, mid[:-1]))
    right = np.concatenate((mid[1:], nan))
    # A missing neighbor counts as self; a NaN self stays NaN in the sum
    left = np.where(np.isnan(left), mid, left)
    right = np.where(np.isnan(right), mid, right)
    res = (left + mid + right) / 3
    return pa.array(res, type=pa.float32(), from_pandas=True)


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
