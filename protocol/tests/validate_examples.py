#!/usr/bin/env python3
"""Validate every protocol/examples/*.example.json against its schema.

Each example file is matched to a schema by stripping ``.example.json``
and looking up ``protocol/messages/<name>.schema.json``.
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import json
import sys
from pathlib import Path

from invariants import check_doc
from jsonschema import Draft202012Validator
from referencing import Registry, Resource

# ruff: noqa: T201 - allow print as simple CLI interface

# Resolve protocol/ relative to this file so the script runs from anywhere
PROTOCOL_DIR = Path(__file__).resolve().parent.parent


def load_registry() -> Registry:
    """Register every schema in protocol/ by its $id so $refs resolve."""
    common = json.loads((PROTOCOL_DIR / 'common.schema.json').read_text())
    resources = [(common['$id'], Resource.from_contents(common))]
    for path in (PROTOCOL_DIR / 'messages').glob('*.schema.json'):
        schema = json.loads(path.read_text())
        resources.append((schema['$id'], Resource.from_contents(schema)))
    return Registry().with_resources(resources)


def main() -> int:
    """Validate each example; return non-zero on any failure."""
    registry = load_registry()
    # Stream validator: every example must also match the top-level oneOf
    stream_schema = json.loads(
        (PROTOCOL_DIR / 'stream.schema.json').read_text()
    )
    stream_validator = Draft202012Validator(stream_schema, registry=registry)
    failures = 0
    # One pass per example file
    for path in sorted((PROTOCOL_DIR / 'examples').glob('*.example.json')):
        msg_type = path.name.removesuffix('.example.json')
        schema_path = PROTOCOL_DIR / 'messages' / f'{msg_type}.schema.json'
        if not schema_path.exists():
            print(f'SKIP {path.name}: no schema at {schema_path.name}')
            continue
        schema = json.loads(schema_path.read_text())
        validator = Draft202012Validator(schema, registry=registry)
        doc = json.loads(path.read_text())
        # Per-type schema, cross-field invariants, then stream oneOf
        schema_errors = [e.message for e in validator.iter_errors(doc)]
        invariant_errors = check_doc(doc)
        stream_errors = [
            f'stream: {e.message}' for e in stream_validator.iter_errors(doc)
        ]
        all_errors = schema_errors + invariant_errors + stream_errors
        # Increment failures and print if any errors
        if all_errors:
            failures += 1
            print(f'FAIL {path.name}')
            for msg in all_errors:
                print(f'  - {msg}')
        else:
            print(f'OK   {path.name}')
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
