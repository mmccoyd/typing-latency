"""Unit tests for the subsample path of `typing_latency.trial.Trial`."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from typing import Any

import pytest

from typing_latency import config
from typing_latency.trial import Trial

# The subsample geometry the firmware sends: 15 units a code, 20 a ms
SCALE = 15
PER_MS = 20


def _start() -> dict[str, Any]:
    """Return a start doc with separated ranges and an exact goal."""
    return {
        'pattern': 'hash1',
        'bright_a_base_mean': [20, 20],
        'bright_a_base_range': {'min': 19, 'max': 21},
        'bright_b_base_mean': [60, 60],
        'bright_b_base_range': {'min': 59, 'max': 61},
        'bright_b_goal': 47,
        'bright_b_goal_subsample': 702,
        'subsample_scale': SCALE,
        'subsamples_per_ms': PER_MS,
        'monitor_rate_selected_hz': 60,
        'monitor_period_start_us': 16666.667,
    }


def _ab(
    ab_id: int, *, subsamples: bool, n_ms: int = 3, subinterval: int = 0
) -> dict[str, Any]:
    """Return an ab doc of n_ms ms, each subsample its ms index in codes."""
    doc: dict[str, Any] = {
        'id': ab_id,
        'subinterval': subinterval,
        'bright_ms': list(range(n_ms)),
        'bright_mean': [20] * n_ms,
        'bright_median': [20] * n_ms,
        'bright_mad': [1] * n_ms,
        'latency_ms': 1,
        'press_delay_end_us': 0,
        'hid_press_que_us': 0,
        'hid_press_que_from_refresh_us': 0,
        'hid_press_ack_from_press_us': 0,
        'hid_press_ack_frame': 0,
        'hid_release_que_from_press_us': 0,
        'hid_release_ack_from_press_us': 0,
    }
    if subsamples:
        # Subsample k of ms m is m codes plus k units, so both are readable
        doc['bright_subsample_mean'] = [
            (m * SCALE) + k for m in range(n_ms) for k in range(PER_MS)
        ]
    return doc


def test_subsamples_in_codes_at_their_times() -> None:
    """Each subsample lands at its center time, in fractional codes."""
    trial = Trial()
    trial.add_start(_start())
    trial.add_ab(_ab(0, subsamples=True))

    assert trial.brightness is not None
    assert trial.brightness.has_subsamples
    table = trial.brightness.subsample_table().to_pydict()
    assert len(table['bright']) == 3 * PER_MS

    # Ms 0's first subsample is centered 0.475 ms before the press
    assert table['time_ms'][0] == pytest.approx(-0.475)
    assert table['bright'][0] == pytest.approx(0.0)
    # Ms 2's subsample 10 is centered at 2.025 ms, 2 codes and 10 units
    i = (2 * PER_MS) + 10
    assert table['time_ms'][i] == pytest.approx(2.025)
    assert table['bright'][i] == pytest.approx(2 + (10 / SCALE))


def test_exact_goal_in_codes() -> None:
    """The exact goal is the subsample goal over the scale, not rounded."""
    trial = Trial()
    trial.add_start(_start())
    assert trial.start is not None
    assert trial.start.b_goal_exact == pytest.approx(702 / SCALE)


def test_only_the_first_transitions_are_plotted(
    monkeypatch: pytest.MonkeyPatch,
) -> None:
    """Past the limit, subsamples and MAD keep only the first transitions."""
    monkeypatch.setattr(config, 'SUBSAMPLE_TRANSITIONS_PLOTTED', 2)
    trial = Trial()
    trial.add_start(_start())
    for ab_id in range(5):
        trial.add_ab(_ab(ab_id, subsamples=True))

    brightness = trial.brightness
    assert brightness is not None
    assert brightness.subsamples_plotted == 2
    assert brightness.subsamples_sent == 5
    assert set(brightness.subsample_table().to_pydict()['series']) == {0, 1}
    assert set(brightness.mad_table().to_pydict()['series']) == {0, 1}
    # The latencies still count every transition
    assert brightness.transitions == 5
    assert len(trial.latencies) == 5


def test_without_subsamples_nothing_changes() -> None:
    """A run without subsamples keeps every transition's MAD."""
    trial = Trial()
    trial.add_start(_start())
    for ab_id in range(3):
        trial.add_ab(_ab(ab_id, subsamples=False))

    assert trial.brightness is not None
    assert not trial.brightness.has_subsamples
    assert set(trial.brightness.mad_table().to_pydict()['series']) == {0, 1, 2}


def test_a_partial_set_of_subsamples_fails_loud() -> None:
    """A subsample count that isn't a whole set per ms raises."""
    trial = Trial()
    trial.add_start(_start())
    doc = _ab(0, subsamples=True)
    doc['bright_subsample_mean'] = doc['bright_subsample_mean'][:-1]
    with pytest.raises(ValueError, match='subsamples for'):
        trial.add_ab(doc)


def test_an_ab_before_start_is_dropped(
    caplog: pytest.LogCaptureFixture,
) -> None:
    """An ab with no start before it warns and leaves the trial empty."""
    trial = Trial()
    trial.add_ab(_ab(0, subsamples=False))

    assert 'no start document' in caplog.text
    assert trial.brightness is None
    # A later start and ab still work, as series 0
    trial.add_start(_start())
    trial.add_ab(_ab(1, subsamples=False))
    assert trial.brightness is not None
    assert trial.brightness.transitions == 1
