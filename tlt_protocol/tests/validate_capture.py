#!/usr/bin/env python3
"""Validate every doc in a captures directory against the tlt_protocol schemas.

Captures are concatenated-JSON streams from real test runs and live
outside this repo (they carry psutil-sourced host fields). The path is
configurable so the same script works on the maintainer's notes-repo
location, in CI, and on a contributor's local capture dump.

Docs whose ``type`` has no schema yet are skipped and counted. As more
schemas land in the package, the script picks them up automatically.
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import argparse
import json
import os
import sys
from pathlib import Path

from tlt_protocol.validation import build_stream_validator

# ruff: noqa: T201 - allow print as simple CLI interface

# Default captures path; matches where the maintainer's notes repo
# mounts inside the dev container. Override with --captures-dir or
# the TLT_CAPTURES_DIR env var when running elsewhere.
DEFAULT_CAPTURES_DIR = Path('/workspace-notes/tlt_protocol/captures')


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


def parse_args() -> argparse.Namespace:
    """Parse --captures-dir, falling back to env var then the default path."""
    env_default = os.environ.get('TLT_CAPTURES_DIR')
    default = Path(env_default) if env_default else DEFAULT_CAPTURES_DIR
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        '--captures-dir',
        type=Path,
        default=default,
        help=(
            f'Directory of *.json captures to validate '
            f'(default: {default}; override with TLT_CAPTURES_DIR env var).'
        ),
    )
    return parser.parse_args()


def main() -> int:
    """Validate each capture doc; return non-zero on any failure."""
    args = parse_args()
    captures_dir: Path = args.captures_dir
    # Bail early with a friendly message if the path is missing
    if not captures_dir.is_dir():
        print(f'ERROR: captures directory not found: {captures_dir}')
        print('Pass --captures-dir or set TLT_CAPTURES_DIR.')
        return 2

    validator = build_stream_validator()

    failures = 0
    skipped: dict[str, int] = {}
    # Walk each capture, splitting concatenated JSON and validating per type
    for cap_path in sorted(captures_dir.glob('*.json')):
        for idx, doc in enumerate(split_docs(cap_path.read_text())):
            doc_type = doc.get('type', '<no-type>')
            # Count doc types with no schema yet and move on — capture files
            # may include messages from firmware ahead of the host's schemas
            if doc_type not in validator.known_types:
                skipped[doc_type] = skipped.get(doc_type, 0) + 1
                continue
            errors = validator.validate(doc)
            # Increment failures and print if any errors
            if errors:
                failures += 1
                print(f'FAIL {cap_path.name} doc[{idx}] type={doc_type}')
                for msg in errors:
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
