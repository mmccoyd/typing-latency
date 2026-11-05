"""Dataclasses and NamedTuples for test data, such as HidTimes and PreAB."""

from .hid_times import HidTimes
from .latency import Latency
from .pre_ab import PreAB
from .refresh_periods import RefreshPeriods

__all__ = [
    'HidTimes',
    'Latency',
    'PreAB',
    'RefreshPeriods',
]
