"""Schemas, invariants, and version metadata for the firmware-to-host JSON protocol.

The package ships the JSON schemas as data resources. Consumers reach
them through :data:`SCHEMA_DIR`, which is a :class:`Traversable` rooted
at the package — so ``SCHEMA_DIR / 'common.schema.json'`` and
``SCHEMA_DIR / 'messages'`` work the same in a checked-out source tree
and in an installed wheel.

:data:`DATA_FORMAT_VERSION` is the single source of truth for the wire
version the schemas in this package describe. The host emitter stamps
it onto host-replaced ``pre_start`` and ``post_end`` docs and compares
it against the version on incoming docs to flag firmware/host drift.

:func:`build_stream_validator` and :class:`StreamValidator` are the
shared validation surface; both are re-exported here so callers don't
have to reach into :mod:`tlt_protocol.validation`.
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from tlt_protocol._meta import DATA_FORMAT_VERSION, SCHEMA_DIR
from tlt_protocol.validation import StreamValidator, build_stream_validator

__all__ = [
    'DATA_FORMAT_VERSION',
    'SCHEMA_DIR',
    'StreamValidator',
    'build_stream_validator',
]
