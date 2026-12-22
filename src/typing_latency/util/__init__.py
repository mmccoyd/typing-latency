"""Utility functions."""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-Identifier: MIT

from .json import write_doc_to_log
from .util import (
    Range,
    bright_trace,
    bright_with_times,
    close_log,
    copy_to_unique_path,
    new_log_and_close_old,
    rolling_mean,
)

__all__ = [
    'Range',
    'bright_trace',
    'bright_with_times',
    'close_log',
    'copy_to_unique_path',
    'new_log_and_close_old',
    'rolling_mean',
    'write_doc_to_log',
]
