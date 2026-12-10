"""One `ab` message as a record: brightness arrays, latency, HID times."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from collections.abc import Mapping
from dataclasses import dataclass
from typing import Any, Self

import numpy as np
from numpy.typing import NDArray


# No generated equality, as comparing array fields doesn't give one bool
@dataclass(frozen=True, eq=False)
class Ab:
    """One timed A to B transition, with its arrays parsed once.

    Holds only the fields the host graphs.
    The series classes, such as `Brightness` and `HidTimes`,
    each append what they need from it.

    All HID times are in microseconds.
    A sample with no brightness, null on the wire, is NaN in each
    brightness array rather than dropped,
    so the arrays stay aligned with `bright_ms`.
    """

    id: int
    """The transition's id from the device."""
    subinterval: int
    """Subinterval of the monitor refresh interval the press was aimed at."""
    latency_ms: int | None
    """Latency from press queue to B goal crossing, None if not measured."""
    latency_fail_reason: str | None
    """Why there's no latency, or None if there is one."""

    bright_ms: NDArray[np.int16]
    """Time of each ms sample, from the press queue."""
    bright_mean: NDArray[np.float32]
    """Mean brightness of each ms, NaN for no brightness."""
    bright_mad: NDArray[np.float32]
    """Median absolute deviation of each ms, NaN for no brightness."""
    bright_subsample_mean: NDArray[np.float32] | None
    """Every subsample, in subsample units, or None if not sent."""
    bright_fail_reason: str | None
    """Why some brightness is missing, or None if none failed."""

    hid_press_que_us: int
    """Press queue time, from device boot."""
    hid_press_que_from_refresh_us: int
    """Press queue delta from first press, modulo the refresh period."""
    hid_press_ack_from_press_us: int
    """Press acknowledgment delay from the press queue."""
    hid_release_que_from_press_us: int
    """Release queue delay from the press queue."""
    hid_release_ack_from_press_us: int
    """Release acknowledgment delay from the press queue."""

    @classmethod
    def from_doc(cls, doc: Mapping[str, Any]) -> Self:
        """Create Ab from an `ab` doc."""
        # Subsamples are optional, sent only when the firmware is set to do so
        subs = doc.get('bright_subsample_mean')
        return cls(
            id=doc['id'],
            subinterval=doc['subinterval'],
            # Reasons are sent only on a failure
            latency_ms=doc['latency_ms'],
            latency_fail_reason=doc.get('latency_fail_reason'),
            bright_fail_reason=doc.get('bright_fail_reason'),
            # Times are never null, so they keep an int width;
            # the values are float, as numpy reads a null there as NaN
            bright_ms=np.array(doc['bright_ms'], dtype=np.int16),
            bright_mean=np.array(doc['bright_mean'], dtype=np.float32),
            bright_mad=np.array(doc['bright_mad'], dtype=np.float32),
            bright_subsample_mean=(
                None if subs is None else np.array(subs, dtype=np.float32)
            ),
            # HID queue and acknowledgment times
            hid_press_que_us=doc['hid_press_que_us'],
            hid_press_que_from_refresh_us=doc['hid_press_que_from_refresh_us'],
            hid_press_ack_from_press_us=doc['hid_press_ack_from_press_us'],
            hid_release_que_from_press_us=doc['hid_release_que_from_press_us'],
            hid_release_ack_from_press_us=doc['hid_release_ack_from_press_us'],
        )
