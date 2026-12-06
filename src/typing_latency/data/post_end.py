"""The `post_end` message as a record: the host's CPU use during the test."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from collections.abc import Mapping
from dataclasses import dataclass
from typing import Any, Self


@dataclass(frozen=True)
class PostEnd:
    """What the host measured over a test, sent after its `end` message."""

    cpu_percent_during: float | None
    """Overall CPU percent during the test, `None` if not sent."""

    @classmethod
    def from_doc(cls, doc: Mapping[str, Any]) -> Self:
        """Create PostEnd from a `post_end` doc."""
        return cls(cpu_percent_during=doc.get('cpu_percent_during'))
