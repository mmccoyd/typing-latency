"""Test bad serial and log file names."""

import shutil
import subprocess

UV_PATH = shutil.which('uv') or 'uv'


def test_bad_serial_port_name() -> None:
    """Test nicer exit for bad serial port name."""
    bad_serial_port = 'our_bad_serial_port'

    # Run from command line
    result = subprocess.run(  # noqa: S603
        [UV_PATH, 'run', 'graph', 'serial', bad_serial_port],
        check=True,
        capture_output=True,
    )

    # Check nothing thrown
    assert result.returncode == 0
    # Check ERROR and serial port name in stderr output to user
    assert b'Error' in result.stdout
    assert bad_serial_port.encode('utf-8') in result.stdout


def test_bad_log_file_name() -> None:
    """Test nicer exit for bad log file name."""
    bad_file_name = 'our_bad_file_name.yaml'

    # Run from command line
    result = subprocess.run(  # noqa: S603
        [UV_PATH, 'run', 'graph', 'file', bad_file_name],
        check=True,
        capture_output=True,
    )

    # Check nothing thrown
    assert result.returncode == 0
    # Check ERROR and file name in stderr output to user
    assert b'ERROR' in result.stderr
    assert bad_file_name.encode('utf-8') in result.stderr
