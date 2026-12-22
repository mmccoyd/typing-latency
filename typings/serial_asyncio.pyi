"""Minimal local stub for serial_asyncio — surface used by typing_latency only."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from asyncio import StreamReader, StreamWriter

async def open_serial_connection(
    *,
    url: str,
    baudrate: int,
) -> tuple[StreamReader, StreamWriter]: ...
