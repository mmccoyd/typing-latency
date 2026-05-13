"""Validation scripts for the tlt_protocol package.

Phase 4 of the protocol validation plan promotes these scripts to
pytest test modules; until then they run as standalone CLIs via
``uv run --group dev python3 tlt_protocol/tests/validate_*.py``. The
package marker exists so the directory is a real subpackage rather
than an implicit namespace, which keeps lint and future pytest
collection straightforward.
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT
