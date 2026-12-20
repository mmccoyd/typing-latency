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

    Checks arrays for A and B base have the same length
    unless brightness failed,
    that each per-state range contains the min/max of its
    corresponding base brightness array and is null exactly when that
    array has no brightness, that bright_b_goal sits in the
    gap between the ranges when they don't overlap and is null exactly when
    a range is null or they do,
    and that bright_b_goal is the exact goal rounded to whole codes.

    The schema covers which fail reasons go with which nulls;
    these checks cover where the nulls sit.
    """
    # Error return
    errors: list[str] = []
    # Baseline arrays
    base_a = doc['bright_a_base_mean']
    base_b = doc['bright_b_base_mean']
    # 1. Both baseline arrays come from the same sweep size, so lengths must
    #    agree, unless brightness failed and a producer ended one early
    if len(base_a) != len(base_b) and 'bright_fail_reason' not in doc:
        errors.append(
            f'bright_a_base_mean/bright_b_base_mean unequal length: '
            f'len(bright_a_base_mean)={len(base_a)}, '
            f'len(bright_b_base_mean)={len(base_b)}, '
            f'with no bright_fail_reason',
        )
    # 2. Each per-state range spans the subsamples the firmware's
    #    crossing wait compares against, and the array holds their per-ms
    #    means, so the range contains the min and max of the entries
    #    present; it's wider by the subsample noise the means average out.
    #    With no entry present there's nothing to span, so it's null.
    for state in ('a', 'b'):
        present = [v for v in doc[f'bright_{state}_base_mean'] if v is not None]
        rng = doc[f'bright_{state}_base_range']
        if (rng is None) != (not present):
            errors.append(
                f'bright_{state}_base_range={rng} with {len(present)} '
                f'bright_{state}_base_mean entries that are not null; '
                f'it is null exactly when every entry is',
            )
        elif rng is not None and not (
            rng['min'] <= min(present) and max(present) <= rng['max']
        ):
            errors.append(
                f'bright_{state}_base_range does not contain '
                f'bright_{state}_base_mean range: '
                f'bright_{state}_base_range={rng}, '
                f'array spans {min(present)} to {max(present)}',
            )
    # 3. Where the goal sits against the ranges
    errors.extend(_check_start_goal_gap(doc))
    # 4. bright_b_goal is the exact goal rounded half up to whole codes,
    #    as the firmware rounds it for the wire.
    #    The schema has the two null together.
    b_goal = doc['bright_b_goal']
    goal_sub = doc['bright_b_goal_subsample']
    scale = doc['subsample_scale']
    if b_goal is not None and (goal_sub + scale // 2) // scale != b_goal:
        errors.append(
            f'bright_b_goal={b_goal} is not bright_b_goal_subsample='
            f'{goal_sub} / subsample_scale={scale}, rounded half up',
        )
    return errors


def _check_start_goal_gap(doc: Mapping[str, Any]) -> list[str]:
    """Where a start message's bright_b_goal sits against the two ranges.

    bright_b_goal is the device's transition threshold.
    When the ranges are separated it sits in the gap on the B side.
    Bounds are inclusive of the B edge:
    the device pads in a sub-code unit, and both the
    goal and the ranges are rounded to whole codes for the wire,
    so a padding under half a code can round onto that edge.
    Overlapping ranges leave no gap to place it in, so it's null,
    and only then: two ranges that are apart always place a goal,
    even when some baseline reads failed.

    This is a deliberately loose sanity bound, not a re-derivation of
    the firmware's padding formula, so it stays valid if that changes.

    Continues check_start's numbered list as its check 3.
    """
    # Error return
    errors: list[str] = []
    b_goal = doc['bright_b_goal']
    a_range = doc['bright_a_base_range']
    b_range = doc['bright_b_base_range']
    # A null range leaves nothing to compare; the schema makes the goal
    # null there
    if a_range is None or b_range is None:
        return errors
    # Gap bounds as (low, high) so the check holds regardless of
    # direction; None when ranges overlap
    gap: tuple[int, int] | None = None
    if a_range['max'] < b_range['min']:
        # B brighter than A: goal between A's top and B's bottom edge
        gap = (a_range['max'], b_range['min'])
    elif b_range['max'] < a_range['min']:
        # B darker than A: goal between B's top edge and A's bottom
        gap = (b_range['max'], a_range['min'])
    # Two ranges place a goal exactly when they leave a gap, even if some
    # reads failed while sketching them
    if (gap is None) != (b_goal is None):
        errors.append(
            f'bright_b_goal={b_goal} with ranges {a_range} and {b_range}; '
            f'with both ranges, it is null exactly when they overlap',
        )
    # Past that, a gap comes with a goal to place in it
    elif gap is not None and not gap[0] <= b_goal <= gap[1]:
        errors.append(
            f'bright_b_goal outside A-B gap: bright_b_goal={b_goal}, '
            f'expected {gap[0]} <= bright_b_goal <= {gap[1]}',
        )
    return errors


def check_ab(doc: Mapping[str, Any]) -> list[str]:
    """Cross-field invariants for ab messages.

    Checks the bright mean/median/mad/ms arrays are the same length,
    each new bright_ms value is one more than the prior,
    latency_ms, when not null, is present in the bright_ms array,
    press_delay_end_us is at or before hid_press_que_us,
    cross_from_press_us, when present, falls at latency_ms,
    bright_subsample_mean, when present, has a whole set per ms,
    the mean/median/mad arrays are null at the same entries,
    bright_subsample_mean is null for exactly those ms,
    and a never_crossed latency_ms is the last bright_ms entry.

    The schema covers which fail reasons go with which nulls;
    these checks cover where the nulls sit.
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
    #    so it must equal one of the recorded sample times.
    #    A null latency names no sample, so there's nothing to place.
    latency_ms = doc['latency_ms']
    if latency_ms is not None and latency_ms not in time_ms:
        errors.append(
            f'latency_ms={latency_ms} is not in bright_ms; '
            f'must equal one of the recorded sample times',
        )
    # 4. The press is scheduled, then queued, so the schedule can't trail
    #    the queue; the gap is the tester's own lag.
    if doc['press_delay_end_us'] > doc['hid_press_que_us']:
        errors.append(
            f'press_delay_end_us={doc["press_delay_end_us"]} is after '
            f'hid_press_que_us={doc["hid_press_que_us"]}',
        )
    # 5. The crossing is the event latency_ms bins, so it lies in that
    #    ms's window, centered on it. It may precede the window by up to a
    #    subsample, 50 μs, from the interpolation.
    #    The schema allows a crossing only beside a latency that isn't
    #    null, so the latency is a number here.
    cross = doc.get('cross_from_press_us')
    if cross is not None:
        center = latency_ms * 1000
        if not center - 550 <= cross < center + 500:
            errors.append(
                f'cross_from_press_us={cross} is outside latency_ms='
                f'{latency_ms}; expected '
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
    # 7 and 8. Where the nulls sit
    errors.extend(_check_ab_nulls(doc))
    # 9. A never_crossed latency is the floor the full sampling reached,
    #    the last sample's ms, not a crossing
    if (
        doc.get('latency_fail_reason') == 'never_crossed'
        and time_ms
        and latency_ms != time_ms[-1]
    ):
        errors.append(
            f'latency_ms={latency_ms} with never_crossed is not the last '
            f'bright_ms entry, {time_ms[-1]}',
        )
    return errors


def _check_ab_nulls(doc: Mapping[str, Any]) -> list[str]:
    """Where an ab message's null brightness entries may sit.

    A sample with no brightness is null in

    -   all of bright_mean, bright_median, and bright_mad
    -   in the whole of its set of bright_subsample_mean.

    Continues check_ab's numbered list.
    """
    # Error return
    errors: list[str] = []
    # Input arrays
    mean = doc['bright_mean']
    median = doc['bright_median']
    mad = doc['bright_mad']
    time_ms = doc['bright_ms']
    # Entries only line up across arrays of one length, which check 1
    # reports on; nothing here can be placed without it
    if not (len(mean) == len(median) == len(mad) == len(time_ms)):
        return errors
    # 7. A sample with no brightness has none of its three statistics,
    #    so the arrays are null at the same entries
    mean_nulls = _null_entries(mean)
    if not (mean_nulls == _null_entries(median) == _null_entries(mad)):
        errors.append(
            f'bright_mean/bright_median/bright_mad are null at different '
            f'entries: bright_mean at {_brief(mean_nulls)}, '
            f'bright_median at {_brief(_null_entries(median))}, '
            f'bright_mad at {_brief(_null_entries(mad))}',
        )
    # 8. The subsamples go null a ms at a time, for the ms with no
    #    brightness: a ms has all of its set or none of it.
    #    The sets must divide evenly, check 6, to know each one's ms.
    subs = doc.get('bright_subsample_mean')
    if subs is None or not time_ms or len(subs) % len(time_ms) != 0:
        return errors
    per_ms = len(subs) // len(time_ms)
    # The ms whose set disagrees with bright_mean: partly null, or null
    # where the mean isn't, or the reverse
    mismatched = [
        ms
        for ms in range(len(time_ms))
        if any(
            (sub is None) != (mean[ms] is None)
            for sub in subs[ms * per_ms : (ms + 1) * per_ms]
        )
    ]
    if mismatched:
        errors.append(
            f'bright_subsample_mean nulls do not match bright_mean nulls '
            f'at entries {_brief(mismatched)}; a ms has all of its '
            f'subsamples or none',
        )
    return errors


def _null_entries(values: list[int | None]) -> list[int]:
    """Indexes of the null entries of a per-sample array."""
    return [i for i, value in enumerate(values) if value is None]


def _brief(entries: list[int]) -> str:
    """Entries for an error message, cut to the first few of a long list."""
    # A run of failed ms can be hundreds long; the first few place it
    if len(entries) <= 5:
        return str(entries)
    return f'{entries[:5]} and {len(entries) - 5} more'


# The observed refresh fit is reported as a whole or not at all, so a
# reader can test one field and rely on the rest.
OBSERVED_REFRESH_FIELDS = (
    'observed_refresh_period_us',
    'observed_refresh_resid_us',
    'observed_refresh_frames',
    'observed_refresh_crossings',
)


def check_end(doc: Mapping[str, Any]) -> list[str]:
    """Cross-field invariants for end messages.

    Check bin counts sum to the count of latencies_ms entries that aren't
    null, that the two display strings are null exactly when every entry
    is, and that the observed refresh fit arrives whole.

    The schema covers when latency_fail_reason is present.
    """
    # Error return
    errors: list[str] = []
    # Input arrays, and the latencies actually derived
    latencies_ms = doc['latencies_ms']
    bin_counts = doc['bin_counts']
    derived = [lat for lat in latencies_ms if lat is not None]
    # 1. bin_counts is a histogram of the derived latencies, so the total
    #    count must match them; a null entry has nothing to bin
    if sum(bin_counts) != len(derived):
        errors.append(
            f'sum(bin_counts)={sum(bin_counts)} != '
            f'{len(derived)} latencies_ms entries that are not null; '
            f'histogram must bin all and only the recorded latencies',
        )
    # 2. The display strings summarize the derived latencies, so they go
    #    null together, exactly when there's none to summarize
    errors.extend(
        f'{key}={doc[key]!r} with {len(derived)} latencies_ms '
        f'entries that are not null; it is null exactly when '
        f'every entry is'
        for key in ('min_median_max', 'histogram')
        if (doc[key] is None) != (not derived)
    )
    # 3. The refresh fit group is all-or-nothing; a partial group would let
    #    a reader find a period with no residual to judge it by.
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
