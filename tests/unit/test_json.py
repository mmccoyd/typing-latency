"""Unit tests for `typing_latency.util.json`."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import pathlib

import ijson

from typing_latency.util import write_doc_to_log

# One doc per encoder path: pre_start takes the default pretty-printer,
# ab takes the line-per-value encoder.
PRE_START = {'type': 'pre_start', 'host_static': {'cpu_count_logical': 8}}
AB = {'type': 'ab', 'bright': [10, 200, 30], 'time_ms': [1, 2, 3]}


def _write_log(path: pathlib.Path) -> str:
    """Write both docs to a log at path and return its text."""
    with path.open('w', encoding='utf-8') as log:
        write_doc_to_log(log, PRE_START)
        write_doc_to_log(log, AB)
    return path.read_text(encoding='utf-8')


def test_log_ends_with_single_newline(tmp_path: pathlib.Path) -> None:
    """The last doc ends the file with exactly one newline."""
    text = _write_log(tmp_path / 'latest.json')

    assert text.endswith('}\n')
    assert not text.endswith('\n\n')


def test_docs_separated_by_newline_only(tmp_path: pathlib.Path) -> None:
    """Docs start at column 0 with no blank line between them."""
    text = _write_log(tmp_path / 'latest.json')

    assert text.startswith('{')
    assert '}\n{' in text
    assert '\n\n' not in text


def test_log_reads_back_as_docs(tmp_path: pathlib.Path) -> None:
    """The log parses back to the docs written, as file mode reads it."""
    path = tmp_path / 'latest.json'
    _write_log(path)

    # Same ijson call as StreamProcessor's file mode
    with path.open('rb') as file:
        docs = list(ijson.items(file, '', multiple_values=True))

    assert docs == [PRE_START, AB]


# An end with failed transitions, its first entry null in one list
END_NULLS = {
    'type': 'end',
    'latencies_ms': [20, None, 2, None],
    'bin_counts': [0, 2, 0],
    'lead_null': [None, 5],
    'min_median_max': None,
}


def test_null_entries_column_aligned(tmp_path: pathlib.Path) -> None:
    """A null entry is written as `null` in the int columns, not dropped."""
    path = tmp_path / 'latest.json'
    with path.open('w', encoding='utf-8') as log:
        write_doc_to_log(log, END_NULLS)
    text = path.read_text(encoding='utf-8')

    assert '[  20,null,   2,null]' in text
    assert '[null,   5]' in text
    with path.open('rb') as file:
        docs = list(ijson.items(file, '', multiple_values=True))
    assert docs == [END_NULLS]
