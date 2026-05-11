"""General utility functions."""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-Identifier: MIT
import io
import pathlib
import shutil
import textwrap
from typing import NamedTuple

import numpy as np
import pyarrow as pa
from numpy.typing import NDArray


class Range(NamedTuple):
    """Minimum and maximum of some data."""

    min: int
    max: int


def rolling_mean_with_times(arr: NDArray[np.int16]) -> pa.Table:
    """Return Table with rolling means with of three, and times of 0 to n-1.

    Table schema, using float32 for Altair compatibility:
    -   'time_ms': pa.int16
    -   'bright': pa.float32
    """
    return pa.table(
        {
            'time_ms': pa.array(range(len(arr)), type=pa.int16()),
            'bright': rolling_mean(arr),
        }
    )


def rolling_mean(arr: NDArray[np.int16]) -> pa.Array[pa.FloatScalar]:
    """Return rolling mean of three. With ends 2/3 of self + 1/3 of neighbor."""
    if len(arr) == 0:
        msg = 'Array must have at least one value for rolling mean.'
        raise ValueError(msg)
    if len(arr) == 1:
        res = arr.astype(np.float32)
    else:
        res = np.convolve(arr, np.ones(3), 'same').astype(np.float32) / 3.0
    if len(arr) > 2:
        res[0] = (2 * arr[0] + arr[1]) / 3
        res[-1] = (2 * arr[-2] + arr[-1]) / 3
    return pa.array(res, type=pa.float32())


def print_welcome_message() -> None:
    """Print a welcome message to the user."""
    print(  # noqa: T201
        textwrap.dedent("""\
            Serial monitor for the typing latency tester

            Move your window focus to the window for the test.
            Press Ctrl-C here to exit the monitor.
          """)
    )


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


def copy_file_or_to_new(src_path: str, dest_path: str) -> None:
    """Copy a file from src to dest.foo, or to dest_new.foo, if dest exists."""
    src = pathlib.Path(src_path)
    dest = pathlib.Path(dest_path)
    # If nothing at dest, copy there
    if not dest.exists():
        shutil.copy(src, dest)
    else:
        # Build path as dest_new.foo and copy there
        dest_dir = pathlib.Path(dest_path).parent
        dest_stem = pathlib.Path(dest_path).stem
        dest_suffix = pathlib.Path(dest_path).suffix
        dest_new = dest_dir / (dest_stem + '_new' + dest_suffix)
        shutil.copy(src, dest_new)
