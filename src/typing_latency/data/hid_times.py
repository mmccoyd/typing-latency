"""Press and release queue and ack times, for first key of transitions."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from collections.abc import Mapping
from dataclasses import dataclass, field
from typing import Any

import pyarrow as pa
import pyarrow.compute as pc


@dataclass
class HidTimes:
    """Press and release queue and ack times, for first key of transitions.

    The press queue has an absolute time stamp, microseconds from
    device boot.
    The press queue also has a delta from the first press queue,
    modulo the monitor refresh period in use for that press.

    The press acknowledgment, release queue, and release acknowledgment times
    are kept as delays from their matching press queue time.

    All times are in microseconds.

    Together, they help to show
    a) if the device and host are sending and receiving the USB reports
    with the expected timing and delays, and
    b) how the queuing times evenly span the period of the monitor
    refresh interval and if they do so correctly.
    """

    press_us: list[int] = field(default_factory=list)
    """Press queue times of first key of each transition."""
    sub_interval: list[int] = field(default_factory=list)
    """Sub interval of the monitor refresh interval of each transition."""
    press_delta_mod_refresh_us: list[int] = field(default_factory=list)
    """Press delta modulo monitor refresh interval, from first transition."""

    press_ack_delay_us: list[int] = field(default_factory=list)
    """Press acknowledgment delays from press queues."""
    release_delay_us: list[int] = field(default_factory=list)
    """Release queue delays from press queues."""
    release_ack_delay_us: list[int] = field(default_factory=list)
    """Release acknowledgment delays from press queues."""

    def append(
        self,
        doc: Mapping[str, Any],
    ) -> None:
        """Append HID times to the respective lists."""
        self.sub_interval.append(doc['sub_interval'])
        self.press_us.append(doc['hid_press_que_us'])
        self.press_delta_mod_refresh_us.append(
            doc['hid_press_que_from_refresh_us']
        )
        self.press_ack_delay_us.append(doc['hid_press_ack_from_press_us'])
        self.release_delay_us.append(doc['hid_release_que_from_press_us'])
        self.release_ack_delay_us.append(doc['hid_release_ack_from_press_us'])

    def as_table(self) -> pa.Table:
        """Return press and ack times from first transitions press in ms."""
        # Data ranges: pa.uint32 is used even within the monitor refresh interval.
        # More than one pass through the monitor refresh interval might be desired.
        # Currently the only way to do that is to falsely select a low Hz rate.
        # uint16 over flows below a 30 Hz refresh of 33,333.3 microseconds.
        thousand: float = 1000.0
        series = pa.array(range(len(self.press_us)), type=pa.uint16())
        sub_interval = pa.array(self.sub_interval, type=pa.uint16())
        # Raw press microsecond as pyarrow table
        press = pa.array(self.press_delta_mod_refresh_us, type=pa.uint32())
        # Adjust to be from start of refresh interval, and convert to milliseconds
        press_ack = pc.divide(pc.add(self.press_ack_delay_us, press), thousand)
        # Convert press to milliseconds as well
        press = pc.divide(press, thousand)
        return pa.Table.from_arrays(
            [series, sub_interval, press, press_ack],
            ['series', 'sub_interval', 'press', 'press_ack'],
        )
