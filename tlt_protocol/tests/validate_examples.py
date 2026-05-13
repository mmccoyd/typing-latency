#!/usr/bin/env python3
"""Validate every example shipped with the tlt_protocol package against its schema.

Each example file is matched to a schema by stripping ``.example.json``
and looking up ``messages/<name>.schema.json``. The package's schemas
and examples are reached through :data:`tlt_protocol.SCHEMA_DIR` so the
script works against an installed wheel or the in-tree source.
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import json
import sys

from jsonschema import Draft202012Validator
from referencing import Registry, Resource
from tlt_protocol import SCHEMA_DIR
from tlt_protocol.invariants import check_doc

# ruff: noqa: T201 - allow print as simple CLI interface


def load_registry() -> Registry:
    """Register every schema in the package by its $id so $refs resolve."""
    # Common envelope + shared $defs
    common = json.loads((SCHEMA_DIR / 'common.schema.json').read_text())
    resources = [(common['$id'], Resource.from_contents(common))]
    # Per-message schemas
    for path in (SCHEMA_DIR / 'messages').iterdir():
        if path.name.endswith('.schema.json'):
            schema = json.loads(path.read_text())
            resources.append((schema['$id'], Resource.from_contents(schema)))
    return Registry().with_resources(resources)


def main() -> int:
    """Validate each example; return non-zero on any failure."""
    registry = load_registry()
    # Stream validator: every example must also match the top-level oneOf
    stream_schema = json.loads(
        (SCHEMA_DIR / 'stream.schema.json').read_text()
    )
    stream_validator = Draft202012Validator(stream_schema, registry=registry)
    failures = 0
    # One pass per example file, sorted for stable output
    examples = sorted(
        (SCHEMA_DIR / 'examples').iterdir(),
        key=lambda p: p.name,
    )
    for path in examples:
        if not path.name.endswith('.example.json'):
            continue
        msg_type = path.name.removesuffix('.example.json')
        schema_path = SCHEMA_DIR / 'messages' / f'{msg_type}.schema.json'
        if not schema_path.is_file():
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
