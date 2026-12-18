"""Context data from the user, host static, or host dynamic."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import datetime as dt
from collections import defaultdict
from typing import TypedDict

# External packages used for a more detailed host info
# If privacy concerns warrant,
# these can be replaced with defaults below and commented out here
import cpuinfo as m_cpuinfo
import psutil

#
## Context data types
#


class User(TypedDict):
    """Strings provided by the user to the application."""

    app_name: str
    note: str
    note_b1: str
    note_b2: str
    note_b3: str
    note_b4: str
    note_b_extra: str
    note_log: str


class HostStatic(TypedDict):
    """Static computer information such as processor and memory."""

    time: str
    """Time data was retrieved, such as '2026-01-01T14:25:30'."""
    cpu_arch: str
    """CPU architecture, e.g. 'X86_64', 'ARM_9'"""
    cpu_brand_raw: str
    """CPU brand string, e.g. 'Intel(R) Core(TM) i7-9750H CPU @ 2.60GHz'."""
    cpu_count_logical: int | None
    """Number of logical CPU cores, e.g. 8. None if psutil cannot determine."""
    cpu_count_physical: int | None
    """Number of physical CPU cores, e.g. 4. None if psutil cannot determine."""
    memory_total_mb: int
    """Total physical memory in MB (1024^2 bytes), e.g. 16384.

    MB rather than GB so 24 GiB and 22 GiB machines doesn't both round to
    23 GiB. The host renders GB at one decimal for display."""
    uptime: str
    """Host uptime as ISO 8601 duration, days/hours/minutes only.

    Always all three components, e.g. 'P9DT5H30M', 'P0DT2H34M',
    'P0DT0H0M'. Weeks and seconds are never used. Days is the
    norm for other uptime reports. Fixed format also
    helps any regex parses."""
    python_version: str
    """Python version string, e.g. '3.14.2.final.0 (64 bit)'."""


class HostDynamic(TypedDict):
    """Dynamic computer information such as CPU load."""

    time: str
    """Time data was retrieved, such as '2026-01-01T14:25:30'."""
    cpu_freq: dict[str, int] | None
    """The current, min, and max CPU frequency in MHz, rounded to whole MHz.

    E.g. {'current': 2600, 'min': 800, 'max': 4500}.
    None if psutil cannot determine, as on some virtual machines and ARM
    boards."""
    memory_used_percent: float
    """Memory used as a percentage, one decimal, e.g. 65.3."""
    load_one_minute: float
    """One-minute load average normalized by CPU count, two decimals, e.g. 0.08.

    Two decimals because typical idle loads round to 0.0 at one decimal."""
    cpu_percent: float
    """Overall CPU usage as a percentage, one decimal, e.g. 45.2."""


#
## Methods to get context data from the host
#


def _build_uptime_str() -> str:
    """Build uptime as ISO 8601 duration in days/hours/minutes.

    Reads as 'P<D>DT<H>H<M>M' so it's still human-readable in
    the days/hours/minutes shape that `uptime`/`top` show. The
    fixed three-component form is a side benefit — one regex
    parses every value. Weeks and seconds aren't used; minute
    granularity matches `uptime`/`top`.
    """
    boot_time_seconds = psutil.boot_time()
    boot_time = dt.datetime.fromtimestamp(boot_time_seconds)  # noqa: DTZ006
    now = dt.datetime.now()  # noqa: DTZ005
    uptime = now - boot_time  # local times only; tz irrelevant for duration
    total_seconds = int(uptime.total_seconds())
    days, rem = divmod(total_seconds, 86400)
    hours, rem = divmod(rem, 3600)
    minutes = rem // 60
    return f'P{days}DT{hours}H{minutes}M'


def now_local_str() -> str:
    """Return current local time as ISO 8601 extended, with no time zone.

    To the second, such as `2026-12-08T07:39:58`.
    The zone is left out as a privacy measure.
    """
    return dt.datetime.now().isoformat(timespec='seconds')  # noqa: DTZ005


def cpu_percent_since_last_call() -> float:
    """Return average CPU load percentage, in percent since last call."""
    return psutil.cpu_percent(percpu=False)


def host_static_data() -> HostStatic:
    """Return static host computer information such as processor and memory."""
    # Skipping OS from platform.system() as likely constant
    #   and people can add in a note.
    # Skipping cpuinfo 'bits', as generally redundant with arch

    cpuinfo = defaultdict(str, m_cpuinfo.get_cpu_info())
    return HostStatic(
        time=now_local_str(),
        cpu_arch=cpuinfo['arch'],
        cpu_brand_raw=cpuinfo['brand_raw'],
        cpu_count_logical=psutil.cpu_count(logical=True),
        cpu_count_physical=psutil.cpu_count(logical=False),
        memory_total_mb=psutil.virtual_memory().total // (1024 * 1024),
        uptime=_build_uptime_str(),
        python_version=cpuinfo['python_version'],
    )


def host_dynamic_data() -> HostDynamic:
    """Return dynamic host computer information such as load and cpu percent."""
    # Round raw psutil floats at the protocol boundary so the wire format
    # carries only the precision each field can meaningfully support:
    # -   cpu_freq in whole MHz (sub-MHz is sampling noise),
    # -   load to two decimals (one decimal collapses typical idle loads to 0.0),
    # -   cpu and memory percent to one decimal.
    # psutil returns None where the platform reports no frequency
    freq_raw = psutil.cpu_freq()
    cpu_freq = (
        {k: round(v) for k, v in freq_raw._asdict().items()}
        if freq_raw is not None
        else None
    )
    load_normalized = psutil.getloadavg()[0] / (psutil.cpu_count() or 1)
    return HostDynamic(
        time=now_local_str(),
        cpu_freq=cpu_freq,
        memory_used_percent=round(psutil.virtual_memory().percent, 1),
        load_one_minute=round(load_normalized, 2),
        cpu_percent=round(psutil.cpu_percent(interval=0.1), 1),
    )
