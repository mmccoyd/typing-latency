"""Minimal local stub for jsonschema — surface used by tlt_protocol only."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from collections.abc import Iterator, Mapping
from typing import Any

from referencing import Registry

# Raised (and yielded by iter_errors) for any schema violation
class ValidationError(Exception):
    message: str

# Draft 2020-12 validator — the only validator class tlt_protocol constructs
class Draft202012Validator:
    def __init__(
        self,
        schema: Mapping[str, Any],
        *,
        registry: Registry[Any] = ...,
    ) -> None: ...

    # Iterates over all schema violations for one instance
    def iter_errors(
        self, instance: Any,
    ) -> Iterator[ValidationError]: ...
