"""Package-level constants shared by the public API and the validator.

``SCHEMA_DIR`` and ``DATA_FORMAT_VERSION`` live here so that
:mod:`tlt_protocol.validation` can import them without triggering a
circular import through :mod:`tlt_protocol`'s ``__init__``. The public
``tlt_protocol`` namespace re-exports both names, so external callers
keep importing from the top-level package.
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from importlib.resources import files
from importlib.resources.abc import Traversable

# Resource root for schemas and examples shipped with the package
SCHEMA_DIR: Traversable = files(__package__)

# Wire-protocol version this package's schemas describe
DATA_FORMAT_VERSION = '0.2.0-alpha.1'
