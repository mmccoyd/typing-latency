"""Validate every doc in a captures directory against the tlt_protocol schemas.

Captures are concatenated-JSON streams from real test runs and
live outside this repo (they carry psutil-sourced host fields).

The path defaults to the maintainer's notes mount and is
overridable via the ``TLT_CAPTURES_DIR`` env var so a contributor
without the mount, or CI, can point it elsewhere — or skip the
module cleanly when the directory is absent.

Docs whose ``type`` has no schema yet are skipped silently; as
more schemas land in the package, the test picks them up
automatically. A failure names the capture file, the doc index
within the file, and the failing field via the validator's error
list.
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import json
import os
from pathlib import Path
from typing import Any

import pytest

from tlt_protocol import StreamValidator, build_stream_validator

# Default points at the maintainer's notes-repo mount; override
# via TLT_CAPTURES_DIR to redirect for a contributor or CI.
DEFAULT_CAPTURES_DIR = Path('/workspace/notes/tlt_protocol/captures')


def _captures_dir() -> Path:
    """Resolve the captures directory from env var or default."""
    env = os.environ.get('TLT_CAPTURES_DIR')
    return Path(env) if env else DEFAULT_CAPTURES_DIR


def _split_docs(text: str) -> list[dict[str, Any]]:
    """Split concatenated JSON into a list of dicts by brace depth.

    The wire format streams documents back-to-back with no
    separator, so we track brace depth and emit each top-level
    object as it closes.
    """
    docs: list[dict[str, Any]] = []
    buf = ''
    depth = 0
    for ch in text:
        buf += ch
        # Open brace: enter a deeper level
        if ch == '{':
            depth += 1
        # Close brace: leaving the current level, emit when back to top
        elif ch == '}':
            depth -= 1
            if depth == 0:
                docs.append(json.loads(buf))
                buf = ''
    return docs


# Discover capture files at collection time so pytest reports one
# parametrized case per file.
CAPTURES_DIR = _captures_dir()
CAPTURE_FILES = (
    sorted(CAPTURES_DIR.glob('*.json')) if CAPTURES_DIR.is_dir() else []
)

# Skip the whole module if the captures directory is absent — keeps
# the suite green for contributors without the notes mount.
if not CAPTURE_FILES:
    pytestmark = pytest.mark.skip(
        reason=(
            f'No captures in {CAPTURES_DIR}; set TLT_CAPTURES_DIR to override.'
        ),
    )


@pytest.fixture(scope='module')
def validator() -> StreamValidator:
    """Build the shared validator once per test module."""
    return build_stream_validator()


@pytest.mark.parametrize('cap_path', CAPTURE_FILES, ids=lambda p: p.name)
def test_capture_validates(validator: StreamValidator, cap_path: Path) -> None:
    """Each recognized doc in the capture passes validation.

    Failure messages name the doc index and the validator's error
    list so a regression points at the specific doc and field.
    """
    docs = _split_docs(cap_path.read_text())
    failures: list[str] = []
    for idx, doc in enumerate(docs):
        doc_type = doc.get('type', '<no-type>')
        # Skip types with no schema yet; capture files may include
        # firmware messages ahead of the host's schema set.
        if doc_type not in validator.known_types:
            continue
        errors = validator.validate(doc)
        if errors:
            failures.append(f'doc[{idx}] type={doc_type}: ' + '; '.join(errors))
    assert not failures, '\n'.join(failures)
