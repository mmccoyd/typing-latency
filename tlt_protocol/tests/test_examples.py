"""Validate every example shipped with the tlt_protocol package.

Each ``*.example.json`` under ``examples/`` is checked through the
shared :class:`tlt_protocol.validation.StreamValidator`:
per-type schema, cross-field invariants, top-level stream ``oneOf``.

The directory invariant is that every file is a
``*.example.json`` whose ``type`` has a matching schema in
``messages/``.
Either invariant breaking surfaces as a noisy
failure rather than being quietly filtered.
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import json
from pathlib import Path

import pytest

from tlt_protocol import SCHEMA_DIR, StreamValidator, build_stream_validator

# Discover examples at collection time so pytest reports one
# parametrized case per file; a regression points at the exact
# example name.
EXAMPLES = sorted(
    (SCHEMA_DIR / 'examples').iterdir(),
    key=lambda p: p.name,
)


@pytest.fixture(scope='module')
def validator() -> StreamValidator:
    """Build the shared validator once per test module."""
    return build_stream_validator()


@pytest.mark.parametrize('path', EXAMPLES, ids=lambda p: p.name)
def test_example_validates(validator: StreamValidator, path: Path) -> None:
    """Each example doc passes schema, invariants, and the stream oneOf."""
    doc = json.loads(path.read_text())
    errors = validator.validate(doc)
    assert not errors, '\n'.join(errors)
