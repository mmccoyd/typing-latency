"""Cross-field invariants for protocol messages.

These rules can't be expressed cleanly in JSON Schema; they run as a
companion check after schema validation.

Each per-type function has

-   Input: a JSON document dictionary
-   Return: a list of error strings (empty means clean).

Each check function assumes the schema check has already passed,
so the fields exist and have the right types.
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from collections.abc import Callable, Mapping
from typing import Any

# Signature shared by every per-type invariant check
InvariantCheck = Callable[[Mapping[str, Any]], list[str]]


def check_start(doc: Mapping[str, Any]) -> list[str]:
    """Cross-field invariants for start messages.

    Checks arrays for A and B base have the same length,
    that each per-state separation contains the min/max of its
    corresponding base brightness array, and that b_goal sits in the
    gap between the ranges when they don't overlap.
    """
    # Error return
    errors: list[str] = []
    # Baseline arrays
    base_a = doc['a_base_brights']
    base_b = doc['b_base_brights']
    # 1. Both baseline arrays come from the same sweep size, so lengths must agree
    if len(base_a) != len(base_b):
        errors.append(
            f'a_base_brights/b_base_brights unequal length: '
            f'len(a_base_brights)={len(base_a)}, '
            f'len(b_base_brights)={len(base_b)}',
        )
    # 2. Each per-state separation spans the sub-samples the firmware's
    #    crossing wait compares against, and the array holds their per-ms
    #    means, so the range contains the array's min and max; it's wider
    #    by the sub-sample noise the means average out
    for state in ('a', 'b'):
        base = doc[f'{state}_base_brights']
        sep = doc[f'{state}_separation']
        if not (sep['min'] <= min(base) and max(base) <= sep['max']):
            errors.append(
                f'{state}_separation does not contain {state}_base_brights '
                f'range: {state}_separation={sep}, '
                f'array spans {min(base)} to {max(base)}',
            )
    # 3. b_goal is the device's transition threshold.
    #    When the ranges are separated it sits in the gap on the B side.
    #    Bounds are inclusive of the B edge:
    #    the device pads in a sub-code unit, and both the
    #    goal and the ranges are rounded to whole codes for the wire,
    #    so a padding under half a code can round onto that edge.
    #    Overlap (an aborted run) makes b_goal meaningless,
    #    so skip the check there.
    #    This is a deliberately loose sanity bound, not a re-derivation of
    #    the firmware's padding formula, so it stays valid if that changes.
    b_goal = doc['b_goal']
    a_sep = doc['a_separation']
    b_sep = doc['b_separation']
    # Gap bounds as (low, high) so the check holds regardless of direction;
    # None when ranges overlap.
    gap: tuple[int, int] | None = None
    if a_sep['max'] < b_sep['min']:
        # B brighter than A: goal between A's top and B's bottom edge.
        gap = (a_sep['max'], b_sep['min'])
    elif b_sep['max'] < a_sep['min']:
        # B darker than A: goal between B's top edge and A's bottom.
        gap = (b_sep['max'], a_sep['min'])
    if gap is not None and not gap[0] <= b_goal <= gap[1]:
        errors.append(
            f'b_goal outside A-B gap: b_goal={b_goal}, '
            f'expected {gap[0]} <= b_goal <= {gap[1]}',
        )
    return errors


def check_ab(doc: Mapping[str, Any]) -> list[str]:
    """Cross-field invariants for ab messages.

    Checks bright/mad/mean/time_ms sample arrays are the same length,
    each new time_ms_samples value is one more than the prior,
    latency_ms is present in the time_ms_samples array,
    press_schedule_us is at or before hid_press_que_timestamp_us,
    and cross_from_press_us, when present, falls at latency_ms.
    """
    # Error return
    errors: list[str] = []
    # Input arrays
    bright = doc['bright_samples']
    mad = doc['mad_samples']
    mean = doc['mean_samples']
    time_ms = doc['time_ms_samples']
    # 1. The four per-sample arrays are co-indexed, so they must agree on length
    if not (len(bright) == len(mad) == len(mean) == len(time_ms)):
        errors.append(
            f'bright_samples/mad_samples/mean_samples/time_ms_samples '
            f'unequal length: '
            f'len(bright_samples)={len(bright)}, '
            f'len(mad_samples)={len(mad)}, '
            f'len(mean_samples)={len(mean)}, '
            f'len(time_ms_samples)={len(time_ms)}',
        )
    # 2. time_ms_samples is sampled every millisecond, so it must be
    #    [t0, t0+1, ..., t0+n-1] for some starting t0
    if time_ms and time_ms != list(
        range(time_ms[0], time_ms[0] + len(time_ms))
    ):
        errors.append(
            f'time_ms_samples is not sequential with step 1: '
            f'starts {time_ms[:5]}, ends {time_ms[-3:]}',
        )
    # 3. latency_ms is the sample time at which B was detected,
    #    so it must equal one of the recorded sample times
    if doc['latency_ms'] not in time_ms:
        errors.append(
            f'latency_ms={doc["latency_ms"]} is not in time_ms_samples; '
            f'must equal one of the recorded sample times',
        )
    # 4. The press is scheduled, then queued, so the schedule can't trail
    #    the queue; the gap is the tester's own lag.
    if doc['press_schedule_us'] > doc['hid_press_que_timestamp_us']:
        errors.append(
            f'press_schedule_us={doc["press_schedule_us"]} is after '
            f'hid_press_que_timestamp_us={doc["hid_press_que_timestamp_us"]}',
        )
    # 5. The crossing is the event latency_ms bins, so it lies in that
    #    ms's window, centered on it. It may precede the window by up to a
    #    sub-sample, 50 µs, from the interpolation.
    cross = doc.get('cross_from_press_us')
    if cross is not None:
        center = doc['latency_ms'] * 1000
        if not center - 550 <= cross < center + 500:
            errors.append(
                f'cross_from_press_us={cross} is outside latency_ms='
                f'{doc["latency_ms"]}; expected '
                f'{center - 550} <= cross_from_press_us < {center + 500}',
            )
    return errors


# The observed refresh fit is reported as a whole or not at all, so a
# reader can test one field and rely on the rest.
OBSERVED_REFRESH_FIELDS = (
    'observed_refresh_interval_us',
    'observed_refresh_resid_us',
    'observed_refresh_frames',
    'observed_refresh_used',
)


def check_end(doc: Mapping[str, Any]) -> list[str]:
    """Cross-field invariants for end messages.

    Check bin counts sum to the length of the latencies array, and that
    the observed refresh fit arrives whole and fits within the run.
    """
    # Error return
    errors: list[str] = []
    # Input arrays
    latencies = doc['latencies']
    bin_counts = doc['bin_counts']
    # bin_counts is a histogram of latencies, so total count must match
    if sum(bin_counts) != len(latencies):
        errors.append(
            f'sum(bin_counts)={sum(bin_counts)} != '
            f'len(latencies)={len(latencies)}; '
            f'histogram must bin all and only the recorded latencies',
        )
    # The refresh fit group is all-or-nothing; a partial group would let a
    # reader find an interval with no residual to judge it by.
    present = [f for f in OBSERVED_REFRESH_FIELDS if f in doc]
    if present and len(present) != len(OBSERVED_REFRESH_FIELDS):
        missing = [f for f in OBSERVED_REFRESH_FIELDS if f not in doc]
        errors.append(
            f'observed_refresh_* is partial: present={present}, '
            f'missing={missing}; the fit is reported whole or omitted',
        )
    # Transitions used by the fit are drawn from the recorded ones, and
    # fall short of them when a sampling window opened past the B goal.
    used = doc.get('observed_refresh_used')
    if used is not None and used > len(latencies):
        errors.append(
            f'observed_refresh_used={used} > len(latencies)='
            f'{len(latencies)}; the fit cannot use more transitions '
            f'than the run recorded',
        )
    return errors


# Dispatch table — wire-arrival order, extend as more message types
# gain invariants
CHECKS: Mapping[str, InvariantCheck] = {
    'start': check_start,
    'ab': check_ab,
    'end': check_end,
}


def check_doc(doc: Mapping[str, Any]) -> list[str]:
    """Run the invariant check for this doc's type. Unknown types return []."""
    check = CHECKS.get(doc.get('type', ''))
    if check is None:
        return []
    return check(doc)
