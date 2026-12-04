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
    that each per-state range contains the min/max of its
    corresponding base brightness array, that bright_b_goal sits in the
    gap between the ranges when they don't overlap,
    and that bright_b_goal is the exact goal rounded to whole codes.
    """
    # Error return
    errors: list[str] = []
    # Baseline arrays
    base_a = doc['bright_a_base_mean']
    base_b = doc['bright_b_base_mean']
    # 1. Both baseline arrays come from the same sweep size, so lengths must agree
    if len(base_a) != len(base_b):
        errors.append(
            f'bright_a_base_mean/bright_b_base_mean unequal length: '
            f'len(bright_a_base_mean)={len(base_a)}, '
            f'len(bright_b_base_mean)={len(base_b)}',
        )
    # 2. Each per-state range spans the subsamples the firmware's
    #    crossing wait compares against, and the array holds their per-ms
    #    means, so the range contains the array's min and max; it's wider
    #    by the subsample noise the means average out
    for state in ('a', 'b'):
        base = doc[f'bright_{state}_base_mean']
        rng = doc[f'bright_{state}_base_range']
        if not (rng['min'] <= min(base) and max(base) <= rng['max']):
            errors.append(
                f'bright_{state}_base_range does not contain '
                f'bright_{state}_base_mean range: '
                f'bright_{state}_base_range={rng}, '
                f'array spans {min(base)} to {max(base)}',
            )
    # 3. bright_b_goal is the device's transition threshold.
    #    When the ranges are separated it sits in the gap on the B side.
    #    Bounds are inclusive of the B edge:
    #    the device pads in a sub-code unit, and both the
    #    goal and the ranges are rounded to whole codes for the wire,
    #    so a padding under half a code can round onto that edge.
    #    Overlap (an aborted run) makes bright_b_goal meaningless,
    #    so skip the check there.
    #    This is a deliberately loose sanity bound, not a re-derivation of
    #    the firmware's padding formula, so it stays valid if that changes.
    b_goal = doc['bright_b_goal']
    a_range = doc['bright_a_base_range']
    b_range = doc['bright_b_base_range']
    # Gap bounds as (low, high) so the check holds regardless of direction;
    # None when ranges overlap.
    gap: tuple[int, int] | None = None
    if a_range['max'] < b_range['min']:
        # B brighter than A: goal between A's top and B's bottom edge.
        gap = (a_range['max'], b_range['min'])
    elif b_range['max'] < a_range['min']:
        # B darker than A: goal between B's top edge and A's bottom.
        gap = (b_range['max'], a_range['min'])
    if gap is not None and not gap[0] <= b_goal <= gap[1]:
        errors.append(
            f'bright_b_goal outside A-B gap: bright_b_goal={b_goal}, '
            f'expected {gap[0]} <= bright_b_goal <= {gap[1]}',
        )
    # 4. bright_b_goal is the exact goal rounded half up to whole codes,
    #    as the firmware rounds it for the wire
    goal_sub = doc['bright_b_goal_subsample']
    scale = doc['subsample_scale']
    if (goal_sub + scale // 2) // scale != b_goal:
        errors.append(
            f'bright_b_goal={b_goal} is not bright_b_goal_subsample='
            f'{goal_sub} / subsample_scale={scale}, rounded half up',
        )
    return errors


def check_ab(doc: Mapping[str, Any]) -> list[str]:
    """Cross-field invariants for ab messages.

    Checks the bright mean/median/mad/ms arrays are the same length,
    each new bright_ms value is one more than the prior,
    latency_ms is present in the bright_ms array,
    press_schedule_us is at or before hid_press_que_us,
    cross_from_press_us, when present, falls at latency_ms,
    and bright_subsample_mean, when present, has a whole set per ms.
    """
    # Error return
    errors: list[str] = []
    # Input arrays
    mean = doc['bright_mean']
    median = doc['bright_median']
    mad = doc['bright_mad']
    time_ms = doc['bright_ms']
    # 1. The four per-sample arrays are co-indexed, so they must agree on length
    if not (len(mean) == len(median) == len(mad) == len(time_ms)):
        errors.append(
            f'bright_mean/bright_median/bright_mad/bright_ms '
            f'unequal length: '
            f'len(bright_mean)={len(mean)}, '
            f'len(bright_median)={len(median)}, '
            f'len(bright_mad)={len(mad)}, '
            f'len(bright_ms)={len(time_ms)}',
        )
    # 2. bright_ms is sampled every millisecond, so it must be
    #    [t0, t0+1, ..., t0+n-1] for some starting t0
    if time_ms and time_ms != list(
        range(time_ms[0], time_ms[0] + len(time_ms))
    ):
        errors.append(
            f'bright_ms is not sequential with step 1: '
            f'starts {time_ms[:5]}, ends {time_ms[-3:]}',
        )
    # 3. latency_ms is the sample time at which B was detected,
    #    so it must equal one of the recorded sample times
    if doc['latency_ms'] not in time_ms:
        errors.append(
            f'latency_ms={doc["latency_ms"]} is not in bright_ms; '
            f'must equal one of the recorded sample times',
        )
    # 4. The press is scheduled, then queued, so the schedule can't trail
    #    the queue; the gap is the tester's own lag.
    if doc['press_schedule_us'] > doc['hid_press_que_us']:
        errors.append(
            f'press_schedule_us={doc["press_schedule_us"]} is after '
            f'hid_press_que_us={doc["hid_press_que_us"]}',
        )
    # 5. The crossing is the event latency_ms bins, so it lies in that
    #    ms's window, centered on it. It may precede the window by up to a
    #    subsample, 50 µs, from the interpolation.
    cross = doc.get('cross_from_press_us')
    if cross is not None:
        center = doc['latency_ms'] * 1000
        if not center - 550 <= cross < center + 500:
            errors.append(
                f'cross_from_press_us={cross} is outside latency_ms='
                f'{doc["latency_ms"]}; expected '
                f'{center - 550} <= cross_from_press_us < {center + 500}',
            )
    # 6. The subsamples are a whole set per ms, so their count is a
    #    multiple of the ms count; start's subsamples_per_ms names the
    #    multiple, which a per-message check can't see
    subs = doc.get('bright_subsample_mean')
    if subs is not None and time_ms and len(subs) % len(time_ms) != 0:
        errors.append(
            f'len(bright_subsample_mean)={len(subs)} is not a whole '
            f'multiple of len(bright_ms)={len(time_ms)}',
        )
    return errors


# The observed refresh fit is reported as a whole or not at all, so a
# reader can test one field and rely on the rest.
OBSERVED_REFRESH_FIELDS = (
    'observed_refresh_period_us',
    'observed_refresh_resid_us',
    'observed_refresh_frames',
    'observed_refresh_used',
)


def check_end(doc: Mapping[str, Any]) -> list[str]:
    """Cross-field invariants for end messages.

    Check bin counts sum to the length of the latencies_ms array, and that
    the observed refresh fit arrives whole.
    """
    # Error return
    errors: list[str] = []
    # Input arrays
    latencies_ms = doc['latencies_ms']
    bin_counts = doc['bin_counts']
    # bin_counts is a histogram of latencies_ms, so total count must match
    if sum(bin_counts) != len(latencies_ms):
        errors.append(
            f'sum(bin_counts)={sum(bin_counts)} != '
            f'len(latencies_ms)={len(latencies_ms)}; '
            f'histogram must bin all and only the recorded latencies',
        )
    # The refresh fit group is all-or-nothing; a partial group would let a
    # reader find a period with no residual to judge it by.
    present = [f for f in OBSERVED_REFRESH_FIELDS if f in doc]
    if present and len(present) != len(OBSERVED_REFRESH_FIELDS):
        missing = [f for f in OBSERVED_REFRESH_FIELDS if f not in doc]
        errors.append(
            f'observed_refresh_* is partial: present={present}, '
            f'missing={missing}; the fit is reported whole or omitted',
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
