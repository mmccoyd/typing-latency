"""End-to-end: `tlt-graph file` against a sample log produces latest.png."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import os
import pathlib
import shutil
import subprocess

UV_PATH = shutil.which('uv') or 'uv'
PROJ_ROOT = pathlib.Path(__file__).parent.parent
INPUT_LOG_PATH = PROJ_ROOT / 'tests/data' / 'simple_log'
INPUT_LOG_FILE = 'simple_log.json'
OUTPUT_FILE = 'latest.png'


def test_log_creates_image_file(tmp_path: pathlib.Path) -> None:
    """Test creates a new image file from a JSON log file."""
    # Copy log file to tmp dir, cd there, run, check for latest.png

    # Copy input log file to temp dir
    shutil.copy2(
        INPUT_LOG_PATH / INPUT_LOG_FILE,
        tmp_path / INPUT_LOG_FILE,
    )

    # Change to temp dir
    os.chdir(tmp_path)

    # Run from command line
    subprocess.run(  # noqa: S603
        [UV_PATH, 'run', 'tlt-graph', 'file', INPUT_LOG_FILE],
        check=True,
    )

    # Check image file created
    assert pathlib.Path(tmp_path / OUTPUT_FILE).exists()
