"""The `pre_start` message as a record: user and host context."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from collections.abc import Mapping
from dataclasses import dataclass
from typing import Any, Self

from typing_latency import context


@dataclass(frozen=True)
class PreStart:
    """The context a test started in, from the user and the host.

    Each is `None` if the message lacks it,
    as in a capture straight from the tester, before the host adds them.
    """

    host_static: context.HostStatic | None = None
    """Static computer information such as processor and memory."""
    user_input: context.User | None = None
    """Strings provided by the user, such as the app name and notes."""
    host_dynamic: context.HostDynamic | None = None
    """Dynamic computer information such as CPU load, before the test."""

    @classmethod
    def from_doc(cls, doc: Mapping[str, Any]) -> Self:
        """Create PreStart from a `pre_start` doc."""
        return cls(
            host_static=doc.get('host_static'),
            user_input=doc.get('user_input'),
            host_dynamic=doc.get('host_dynamic'),
        )
