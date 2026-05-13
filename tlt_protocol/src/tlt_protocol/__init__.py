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
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from importlib.resources import files
from importlib.resources.abc import Traversable

# Resource root for schemas and examples shipped with the package
SCHEMA_DIR: Traversable = files(__name__)

# Wire-protocol version this package's schemas describe
DATA_FORMAT_VERSION = '0.1.0'

__all__ = ['DATA_FORMAT_VERSION', 'SCHEMA_DIR']
