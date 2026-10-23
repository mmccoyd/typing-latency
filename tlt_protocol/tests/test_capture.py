"""Validate concatenated-JSON streams against the tlt_protocol schemas.

Two sources feed the same check. Captures are streams from real test
runs and live outside this repo (they carry psutil-sourced host
fields); their path defaults to the maintainer's notes mount and is
overridable via the ``TLT_CAPTURES_DIR`` env var so a contributor
without the mount, or CI, can point it elsewhere. Doc example streams
ship inside this repo under ``docs/source/_static``, so they validate
everywhere, including CI, with no mount at all.

Each source skips on its own when its files are absent, so a missing
notes mount doesn't take the doc examples down with it.
A stream written to another ``data_format_version`` skips too, as the
schemas describe only the current wire shape.

Docs whose ``type`` has no schema yet are skipped silently; as
more schemas land in the package, the tests pick them up
automatically. A failure names the file, the doc index within the
file, and the failing field via the validator's error list.
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import json
import os
from pathlib import Path
from typing import Any

import pytest

from tlt_protocol import (
    DATA_FORMAT_VERSION,
    StreamValidator,
    build_stream_validator,
)

# Default points at the maintainer's notes-repo mount; override
# via TLT_CAPTURES_DIR to redirect for a contributor or CI.
DEFAULT_CAPTURES_DIR = Path('/workspace/notes/project/tlt_protocol/captures')

# Doc examples ship in this repo, so they need no mount. Resolved from
# this file rather than the working directory so the path holds however
# pytest was invoked.
STATIC_DIR = Path(__file__).resolve().parents[2] / 'docs/source/_static'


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


def _stream_failures(validator: StreamValidator, path: Path) -> list[str]:
    """Return one message per invalid doc in the stream at ``path``.

    Skips the stream if it was written to another wire shape: the
    schemas describe only the current ``DATA_FORMAT_VERSION``, and a
    recorded stream can't be brought forward without inventing values.
    """
    docs = _split_docs(path.read_text())
    # A stream carries one version on every envelope; the first says it
    version = docs[0].get('data_format_version') if docs else None
    if version != DATA_FORMAT_VERSION:
        pytest.skip(f'data_format_version {version}, not {DATA_FORMAT_VERSION}')
    failures: list[str] = []
    for idx, doc in enumerate(docs):
        doc_type = doc.get('type', '<no-type>')
        # Skip types with no schema yet; a stream may include
        # firmware messages ahead of the host's schema set.
        if doc_type not in validator.known_types:
            continue
        errors = validator.validate(doc)
        if errors:
            failures.append(f'doc[{idx}] type={doc_type}: ' + '; '.join(errors))
    return failures


# Discover both sources at collection time so pytest reports one
# parametrized case per file. An empty list skips that test on its
# own, which is how a missing notes mount stays green.
CAPTURES_DIR = _captures_dir()
CAPTURE_FILES = (
    sorted(CAPTURES_DIR.glob('*.json')) if CAPTURES_DIR.is_dir() else []
)
# rglob because the doc examples sit in per-topic subdirectories.
STATIC_FILES = sorted(STATIC_DIR.rglob('*.json')) if STATIC_DIR.is_dir() else []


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
    failures = _stream_failures(validator, cap_path)
    assert not failures, '\n'.join(failures)


@pytest.mark.parametrize('doc_path', STATIC_FILES, ids=lambda p: p.name)
def test_doc_example_validates(
    validator: StreamValidator,
    doc_path: Path,
) -> None:
    """Each recognized doc in a published doc example passes validation.

    These back the user documentation, so a schema change that
    invalidates them would otherwise ship unnoticed.
    """
    failures = _stream_failures(validator, doc_path)
    assert not failures, '\n'.join(failures)
