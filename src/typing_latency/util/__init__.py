"""Utility functions."""

from .json import write_doc_to_log
from .util import (
    Range,
    close_log,
    copy_file_or_to_new,
    new_log_and_close_old,
    print_welcome_message,
    rolling_mean,
    rolling_mean_with_times,
)

__all__ = [
    'Range',
    'close_log',
    'copy_file_or_to_new',
    'new_log_and_close_old',
    'print_welcome_message',
    'rolling_mean',
    'rolling_mean_with_times',
    'write_doc_to_log',
]
