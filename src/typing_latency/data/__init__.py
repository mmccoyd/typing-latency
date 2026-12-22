"""Dataclasses and NamedTuples for test data, such as HidTimes and PreAB.

Three kinds:

-   Records hold one message, parsed once:
    `PreStart`, `Start` with its `PreAB`, `Ab`, `End`, and `PostEnd`.
-   Series collect from each `Ab` and return tables:
    `Brightness` and `HidTimes`.
-   Views are built from the others for one graph:
    `Latency` and `RefreshPeriods`.
"""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-Identifier: MIT

from .ab import Ab
from .brightness import Brightness
from .end import End
from .hid_times import HidTimes
from .latency import Latency
from .post_end import PostEnd
from .pre_ab import PreAB
from .pre_start import PreStart
from .refresh_periods import RefreshPeriods
from .start import Start

__all__ = [
    'Ab',
    'Brightness',
    'End',
    'HidTimes',
    'Latency',
    'PostEnd',
    'PreAB',
    'PreStart',
    'RefreshPeriods',
    'Start',
]
