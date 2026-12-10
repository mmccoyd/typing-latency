"""Unit tests for a trial whose transitions report a failed measure.

The failed `ab` docs are the protocol's own examples,
so the host reads what the schema accepts.
"""

import json
import math
from typing import Any

from tlt_protocol import SCHEMA_DIR
from typing_latency import data, util
from typing_latency.graph import ab_prior
from typing_latency.graph import main as m_graph
from typing_latency.trial import Trial


def _example(name: str) -> dict[str, Any]:
    """Return a doc from the protocol's shipped examples."""
    path = SCHEMA_DIR / 'examples' / f'{name}.example.json'
    doc: dict[str, Any] = json.loads(path.read_text(encoding='utf-8'))
    return doc


def _trial(*ab_names: str) -> Trial:
    """Return a trial of the example start and the named ab examples."""
    trial = Trial()
    trial.add_start(_example('start'))
    for name in ab_names:
        trial.add_ab(_example(name))
    return trial


def test_ab_without_brightness_reads_as_nan() -> None:
    """A `[null]` brightness is one NaN sample at ms 0, with both reasons."""
    ab = data.Ab.from_doc(_example('ab_no_brightness'))
    assert ab.latency_ms is None
    assert ab.latency_fail_reason == 'sampling_failed'
    assert ab.bright_fail_reason == 'lapped'
    assert ab.bright_ms.tolist() == [0]
    assert math.isnan(ab.bright_mean[0])
    assert math.isnan(ab.bright_mad[0])


def test_good_ab_has_no_reasons() -> None:
    """A measured transition leaves both reasons None."""
    ab = data.Ab.from_doc(_example('ab'))
    assert ab.latency_ms is not None
    assert ab.latency_fail_reason is None
    assert ab.bright_fail_reason is None


def test_null_brightness_is_null_in_tables() -> None:
    """A sample with no brightness keeps its time, null in bright and MAD."""
    trial = _trial('ab_no_brightness')
    assert trial.brightness is not None
    bright = trial.brightness.table().to_pydict()
    mad = trial.brightness.mad_table().to_pydict()
    assert bright['time_ms'] == [0]
    assert bright['bright'] == [None]
    assert mad['mad'] == [None]


def test_latency_stats_skip_missing() -> None:
    """Statistics and table cover only the latencies present."""
    lat = data.Latency.from_list([30, None, 10, 20, None])
    assert (lat.min, lat.median, lat.max) == (10, 20, 30)
    assert lat.latency.to_pydict() == {'latency': [30, 10, 20]}


def test_latency_with_none_present() -> None:
    """No latency at all gives None statistics and an empty table."""
    lat = data.Latency.from_list([None, None])
    assert (lat.min, lat.median, lat.max) == (None, None, None)
    assert len(lat.latency) == 0


def test_chart_with_some_latencies_missing() -> None:
    """A trial with failed transitions among good ones still charts."""
    trial = _trial('ab', 'ab_never_crossed', 'ab_no_brightness')
    assert trial.latencies[1:] == [None, None]
    m_graph.create_chart(trial).to_dict()


def test_chart_with_no_latencies() -> None:
    """A trial where no transition measured a latency still charts."""
    trial = _trial('ab_never_crossed', 'ab_no_brightness')
    m_graph.create_chart(trial).to_dict()


def test_time_range_spans_every_sample() -> None:
    """The time range covers each transition's samples, `[null]` ones too."""
    trial = _trial('ab_no_brightness', 'ab_never_crossed')
    assert trial.brightness is not None
    assert trial.brightness.time_range == (0, 13)


def test_goal_spans_samples_with_no_latency() -> None:
    """With no latency, the goal line runs across the sample times."""
    start = data.Start.from_doc(_example('start'))
    chart = ab_prior.create_goal_line_chart(
        start.pre_ab.b_goal, util.Range(0, 13)
    )
    rows = chart.data.to_pydict()
    assert rows['x'] == [0, 13]
    assert rows['y'] == [start.pre_ab.b_goal] * 2
