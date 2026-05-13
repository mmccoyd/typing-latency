#!/usr/bin/env python3
"""Validate every doc in protocol/captures/*.json against its schema.

Docs whose ``type`` has no schema yet are skipped and counted.
As more schemas land in protocol/messages/, the script picks them up
automatically.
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


def split_docs(text: str) -> list[dict]:
    """Split concatenated JSON into a list of dicts.

    The wire format streams documents back-to-back with no separator,
    so we track brace depth and emit each top-level object as it closes.
    """
    docs: list[dict] = []
    buf = ''
    depth = 0
    for ch in text:
        buf += ch
        # Increase depth for open brace
        if ch == '{':
            depth += 1
        # Decrease depth for close brace
        elif ch == '}':
            depth -= 1
            # Save document if back to 0
            if depth == 0:
                docs.append(json.loads(buf))
                buf = ''
    return docs


def main() -> int:
    """Validate each capture doc; return non-zero on any failure."""
    registry = load_registry()
    # Build a validator per message type from the schemas on disk
    validators: dict[str, Draft202012Validator] = {}
    for path in (PROTOCOL_DIR / 'messages').glob('*.schema.json'):
        schema = json.loads(path.read_text())
        name = path.name.removesuffix('.schema.json')
        validators[name] = Draft202012Validator(schema, registry=registry)
    # Stream validator: every doc must also match the top-level oneOf
    stream_schema = json.loads(
        (PROTOCOL_DIR / 'stream.schema.json').read_text()
    )
    stream_validator = Draft202012Validator(stream_schema, registry=registry)

    failures = 0
    skipped: dict[str, int] = {}
    # Walk each capture, splitting concatenated JSON and validating per type
    for cap_path in sorted((PROTOCOL_DIR / 'captures').glob('*.json')):
        for idx, doc in enumerate(split_docs(cap_path.read_text())):
            doc_type = doc.get('type', '<no-type>')
            if doc_type not in validators:
                skipped[doc_type] = skipped.get(doc_type, 0) + 1
                continue
            # Per-type schema, then invariants only on schema-clean docs,
            # then stream oneOf (catches doc types missing from stream.schema)
            schema_errors = [
                e.message for e in validators[doc_type].iter_errors(doc)
            ]
            invariant_errors = check_doc(doc) if not schema_errors else []
            stream_errors = [
                f'stream: {e.message}'
                for e in stream_validator.iter_errors(doc)
            ]
            all_errors = schema_errors + invariant_errors + stream_errors
            # Increment failures and print if any errors
            if all_errors:
                failures += 1
                print(f'FAIL {cap_path.name} doc[{idx}] type={doc_type}')
                for msg in all_errors:
                    print(f'  - {msg}')

    # Report counts of doc types we have no schema for yet
    if skipped:
        print()
        print('Skipped (no schema yet):', dict(sorted(skipped.items())))
    print()
    print(f'Capture validation: {failures} failure(s).')
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
