"""Shared validator for the firmware-to-host JSON protocol.

Three callers (the host parser in ``typing_latency.process_stream``
and the two pytest modules under ``tlt_protocol/tests/``) need the
same validation pipeline: per-type schema, cross-field invariants on
schema-clean docs, then the top-level ``stream.schema.json`` ``oneOf``
gate. This module wraps that pipeline once so the construction
isn't reinvented at each callsite.

The :class:`StreamValidator` exposes :meth:`validate` returning a
flat list of error message strings (empty on success), plus a
:attr:`known_types` set for callers that want to detect "no schema
for this type yet" before invoking ``validate``.
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import json
from collections.abc import Mapping
from typing import Any

from jsonschema import Draft202012Validator
from referencing import Registry, Resource

from tlt_protocol._meta import SCHEMA_DIR
from tlt_protocol.invariants import check_doc


class StreamValidator:
    """Per-type + invariants + stream validation for a single wire doc.

    Construct via :func:`build_stream_validator` so the registry and
    per-type validator dict are built once and reused. Callers feed
    one doc at a time to :meth:`validate`.
    """

    def __init__(
        self,
        per_type: dict[str, Draft202012Validator],  # ty: ignore[invalid-type-form]
        stream: Draft202012Validator,  # ty: ignore[invalid-type-form]
    ) -> None:
        """Wrap the per-type validator map and the stream-level validator."""
        # Per-type validators, keyed by the doc's ``type`` field
        self._per_type = per_type
        # Top-level stream.schema.json oneOf validator
        self._stream = stream
        # Frozen snapshot of recognized type names for caller pre-checks
        self._known_types = frozenset(per_type)

    @property
    def known_types(self) -> frozenset[str]:
        """Recognized ``type`` values — one per schema in ``messages/``."""
        return self._known_types

    def validate(self, doc: Mapping[str, Any]) -> list[str]:
        """Return all schema + invariant + stream errors for one doc.

        Per-type schema runs only when ``doc['type']`` is recognized;
        invariants run only on schema-clean input (their contract is
        "schema check has already passed"); the stream validator always
        runs so callers see ``oneOf`` failures for unknown types too.
        """
        doc_type = doc.get('type', '')
        # Per-type schema check, skipped silently for unknown types
        schema_errors: list[str] = []
        if doc_type in self._per_type:
            schema_errors = [
                e.message for e in self._per_type[doc_type].iter_errors(doc)
            ]
        # Invariants assume schema-clean input, so gate on a clean per-type pass
        invariant_errors = check_doc(doc) if not schema_errors else []
        # Stream oneOf — catches unknown types and any envelope-level issue
        stream_errors = [
            f'stream: {e.message}' for e in self._stream.iter_errors(doc)
        ]
        return schema_errors + invariant_errors + stream_errors


def build_stream_validator() -> StreamValidator:
    """Build a :class:`StreamValidator` from the schemas shipped with the package.

    Loads ``common.schema.json``, every ``messages/*.schema.json``, and
    ``stream.schema.json`` from :data:`tlt_protocol.SCHEMA_DIR`; wires
    them through a :class:`referencing.Registry` so ``$ref`` resolves
    across files; and returns a ready-to-use validator.
    """
    # Common envelope first so per-message $refs resolve through the registry
    common = json.loads((SCHEMA_DIR / 'common.schema.json').read_text())
    resources: list[tuple[str, Resource[Any]]] = [
        (common['$id'], Resource.from_contents(common)),
    ]
    # Walk messages/ once; same JSON drives both the registry and per-type dict
    message_schemas: dict[str, Mapping[str, Any]] = {}
    for path in (SCHEMA_DIR / 'messages').iterdir():
        if not path.name.endswith('.schema.json'):
            continue
        schema = json.loads(path.read_text())
        resources.append((schema['$id'], Resource.from_contents(schema)))
        message_schemas[path.name.removesuffix('.schema.json')] = schema
    registry = Registry().with_resources(resources)
    # Per-type validators give sharp error messages on missing-field cases
    per_type = {
        name: Draft202012Validator(schema, registry=registry)
        for name, schema in message_schemas.items()
    }
    # Stream validator: top-level oneOf gating across all message types
    stream_schema = json.loads(
        (SCHEMA_DIR / 'stream.schema.json').read_text()
    )
    stream = Draft202012Validator(stream_schema, registry=registry)
    return StreamValidator(per_type, stream)
