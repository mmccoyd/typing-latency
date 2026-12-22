"""Unit tests for the host context a serial-mode log records."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from typing import NamedTuple

import psutil
import pytest

from typing_latency import context


class _CpuFreq(NamedTuple):
    """The shape `psutil.cpu_freq()` returns, in MHz."""

    current: float
    min: float
    max: float


def test_cpu_freq_none_when_psutil_has_none(
    monkeypatch: pytest.MonkeyPatch,
) -> None:
    """A host that reports no CPU frequency records None, not a crash."""
    # psutil returns None on some virtual machines and ARM boards
    monkeypatch.setattr(psutil, 'cpu_freq', lambda: None)
    assert context.host_dynamic_data()['cpu_freq'] is None


def test_cpu_freq_rounds_to_whole_mhz(monkeypatch: pytest.MonkeyPatch) -> None:
    """A reported frequency keeps its three keys, in whole MHz."""
    # Stand in for psutil's named tuple with the same three fields
    freq = _CpuFreq(current=2600.4, min=800.0, max=4500.6)
    monkeypatch.setattr(psutil, 'cpu_freq', lambda: freq)
    assert context.host_dynamic_data()['cpu_freq'] == {
        'current': 2600,
        'min': 800,
        'max': 4501,
    }
