"""Pytest modules for the tlt_protocol package.

`test_examples.py` validates every shipped example against the
schemas; `test_capture.py` validates real captures on disk when the
captures directory is reachable. Both run through the shared
:class:`tlt_protocol.validation.StreamValidator`.

The package marker exists so the directory is a real subpackage
rather than an implicit namespace, which keeps lint and pytest
collection straightforward.
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT
