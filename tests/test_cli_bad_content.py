"""End-to-end exit behavior when a log file's content isn't a message stream."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import os
import pathlib
import shutil
import subprocess

import pytest

UV_PATH = shutil.which('uv') or 'uv'
PROJ_ROOT = pathlib.Path(__file__).parent.parent
GOOD_LOG = PROJ_ROOT / 'tests/data/simple_log/simple_log.json'


def _run_file(tmp_path: pathlib.Path, name: str) -> bytes:
    """Run `tlt-graph file` on the name, from tmp_path; return its output."""
    os.chdir(tmp_path)
    # Exit code is 0 even on bad input, so check=True only catches a crash
    result = subprocess.run(  # noqa: S603
        [UV_PATH, 'run', 'tlt-graph', 'file', name],
        check=True,
        capture_output=True,
    )
    return result.stdout + result.stderr


# The tail of an `ab` array, as a port opened mid-message delivers it,
# then a message start: the first value parses, as a bare number.
MID_MESSAGE = (
    b'103, 154, 190],\n    "latency_ms": 11\n}\n{\n    "type": "ab"\n}\n'
)


@pytest.mark.parametrize(
    ('content', 'expected'),
    [
        # Cut off partway through the first document
        (GOOD_LOG.read_bytes()[:200], b'not valid JSON'),
        # Not JSON at all
        (b'This is a text file.\n', b'not valid JSON'),
        # Starts mid-message
        (MID_MESSAGE, b'expected a JSON object'),
    ],
    ids=['truncated', 'not_json', 'mid_message'],
)
def test_bad_content_reports_without_traceback(
    tmp_path: pathlib.Path, content: bytes, expected: bytes
) -> None:
    """Bad content gets a framed message, not a traceback."""
    (tmp_path / 'bad.json').write_bytes(content)

    output = _run_file(tmp_path, 'bad.json')

    assert expected in output
    assert b'Traceback' not in output
    assert not (tmp_path / 'latest.png').exists()


def test_directory_as_log_file(tmp_path: pathlib.Path) -> None:
    """A directory given as the log file gets a logger error."""
    (tmp_path / 'a_dir.json').mkdir()

    output = _run_file(tmp_path, 'a_dir.json')

    assert b"can't be read" in output
    assert b'Traceback' not in output
