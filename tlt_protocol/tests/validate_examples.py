#!/usr/bin/env python3
"""Validate every example shipped with the tlt_protocol package.

Each ``*.example.json`` under ``examples/`` is validated through the
shared :class:`tlt_protocol.validation.StreamValidator`, which picks the
right per-type schema by ``doc['type']`` and also enforces the
top-level stream ``oneOf``. The package's schemas and examples are
reached through :data:`tlt_protocol.SCHEMA_DIR` so this script works
against an installed wheel or the in-tree source.

The directory invariant is that every file in ``examples/`` is a
``*.example.json`` whose ``type`` has a matching schema in
``messages/``. Either invariant breaking — a stray file or an example
without its schema — should surface as a noisy failure, not be quietly
filtered, so this script does no defensive filename or known-type
gating.
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import json
import sys

from tlt_protocol.validation import build_stream_validator

from tlt_protocol import SCHEMA_DIR

# ruff: noqa: T201 - allow print as simple CLI interface


def main() -> int:
    """Validate each example; return non-zero on any failure."""
    validator = build_stream_validator()
    failures = 0
    # One pass per example file, sorted for stable output
    examples = sorted(
        (SCHEMA_DIR / 'examples').iterdir(),
        key=lambda p: p.name,
    )
    for path in examples:
        doc = json.loads(path.read_text())
        errors = validator.validate(doc)
        # Increment failures and print if any errors
        if errors:
            failures += 1
            print(f'FAIL {path.name}')
            for msg in errors:
                print(f'  - {msg}')
        else:
            print(f'OK   {path.name}')
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
