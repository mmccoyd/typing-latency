"""End-to-end exit behavior when given a bad target (port or file)."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import shutil
import subprocess

UV_PATH = shutil.which('uv') or 'uv'


def test_bad_serial_port_name() -> None:
    """Bad port surfaces a framed error on stdout; exit code is 0."""
    bad_serial_port = 'our_bad_serial_port'

    result = subprocess.run(  # noqa: S603
        [UV_PATH, 'run', 'tlt-graph', 'serial', bad_serial_port],
        check=True,
        capture_output=True,
    )

    # Clean exit even though the port couldn't be opened.
    assert result.returncode == 0
    # Status UI renders the failure panel on stdout. Title carries
    # the port name; body carries the cause.
    assert bad_serial_port.encode() in result.stdout
    assert b'cannot open' in result.stdout


def test_bad_log_file_name() -> None:
    """Missing log file surfaces a logger error on stderr; exit code is 0."""
    bad_file_name = 'our_bad_file_name.yaml'

    result = subprocess.run(  # noqa: S603
        [UV_PATH, 'run', 'tlt-graph', 'file', bad_file_name],
        check=True,
        capture_output=True,
    )

    # Clean exit even though the file is missing.
    assert result.returncode == 0
    # Logger errors go to stderr via RichHandler — level name and
    # the offending file name both appear there.
    assert b'ERROR' in result.stderr
    assert bad_file_name.encode() in result.stderr
