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


def check_start(doc: Mapping[str, Any]) -> list[str]:
    """Cross-field invariants for start messages.

    Assumes the schema check has already passed, so the fields exist and
    have the right types and arities.
    """
    # Prep return
    errors: list[str] = []
    # Get baseline arrays
    base_a = doc['base_a_bright']
    base_b = doc['base_b_bright']
    # 1. Both baseline arrays come from the same sweep size, so lengths must agree
    if len(base_a) != len(base_b):
        errors.append(
            f'base_a_bright/base_b_bright unequal length: '
            f'len(base_a_bright)={len(base_a)}, '
            f'len(base_b_bright)={len(base_b)}',
        )
    # 2. separation is [[min(base_a), max(base_a)], [min(base_b), max(base_b)]]
    #    — the firmware derives it from the same arrays it emits
    sep = doc['separation']
    expected = [[min(base_a), max(base_a)], [min(base_b), max(base_b)]]
    if sep != expected:
        errors.append(
            f'separation does not match base ranges: '
            f'separation={sep}, expected={expected}',
        )
    return errors


def check_end(doc: Mapping[str, Any]) -> list[str]:
    """Cross-field invariants for end messages.

    Assumes the schema check has already passed, so the fields exist and
    have the right types.
    """
    errors: list[str] = []
    latencies = doc['latencies']
    bin_counts = doc['bin_counts']
    # bin_counts is a histogram of latencies, so total count must match
    if sum(bin_counts) != len(latencies):
        errors.append(
            f'sum(bin_counts)={sum(bin_counts)} != '
            f'len(latencies)={len(latencies)}; '
            f'histogram must bin all and only the recorded latencies',
        )
    return errors


# Dispatch table — extend as more message types gain invariants
CHECKS: Mapping[str, InvariantCheck] = {
    'ab': check_ab,
    'start': check_start,
    'end': check_end,
}


def check_doc(doc: Mapping[str, Any]) -> list[str]:
    """Run the invariant check for this doc's type. Unknown types return []."""
    check = CHECKS.get(doc.get('type', ''))
    if check is None:
        return []
    return check(doc)
