"""Cross-field invariants for protocol messages.

These rules can't be expressed cleanly in JSON Schema; they run as a
companion check after schema validation. Each per-type function takes a
doc dict and returns a list of error strings (empty means clean).
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from collections.abc import Callable, Mapping
from typing import Any

# Signature shared by every per-type invariant check
InvariantCheck = Callable[[Mapping[str, Any]], list[str]]


def check_ab(doc: Mapping[str, Any]) -> list[str]:
    """Cross-field invariants for ab messages.

    Assumes the schema check has already passed, so the fields exist and
    have the right types. The rules here are value-relational.
    """
    errors: list[str] = []
    bright = doc['bright']
    mad = doc['mad']
    time_ms = doc['time_ms']
    # 1. The three per-sample arrays are co-indexed, so they must agree on length
    if not (len(bright) == len(mad) == len(time_ms)):
        errors.append(
            f'bright/mad/time_ms unequal length: '
            f'len(bright)={len(bright)}, len(mad)={len(mad)}, '
            f'len(time_ms)={len(time_ms)}',
        )
    # 2. time_ms is sampled every millisecond, so it must be
    #    [t0, t0+1, ..., t0+n-1] for some starting t0
    if time_ms and time_ms != list(range(time_ms[0], time_ms[0] + len(time_ms))):
        errors.append(
            f'time_ms is not sequential with step 1: '
            f'starts {time_ms[:5]}, ends {time_ms[-3:]}',
        )
    # 3. latency_ms is the sample time at which B was detected,
    #    so it must equal one of the recorded sample times
    if doc['latency_ms'] not in time_ms:
        errors.append(
            f'latency_ms={doc["latency_ms"]} is not in time_ms; '
            f'must equal one of the recorded sample times',
        )
    return errors


# Dispatch table — extend as more message types gain invariants
CHECKS: Mapping[str, InvariantCheck] = {
    'ab': check_ab,
}


def check_doc(doc: Mapping[str, Any]) -> list[str]:
    """Run the invariant check for this doc's type. Unknown types return []."""
    check = CHECKS.get(doc.get('type', ''))
    if check is None:
        return []
    return check(doc)
