"""Minimal local stub for serial_asyncio — surface used by typing_latency only."""

from asyncio import StreamReader, StreamWriter

async def open_serial_connection(
    *,
    url: str,
    baudrate: int,
) -> tuple[StreamReader, StreamWriter]: ...
