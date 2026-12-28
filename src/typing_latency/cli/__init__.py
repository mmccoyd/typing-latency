"""Creates graphs and logs from a JSON serial stream, or graphs a file.

Graphs typing latencies, brightness vs time, and metadata.

Reads latency and brightness data from either a serial port
or a log file. When from a serial port, a log and graph are
created for each typing latency test received on the port.
"""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-Identifier: MIT

# This file is the command line interface and Logger init only.
#
# Its main methods do
#
# - serial: create StreamProcessor with user input
#   and call process_json_stream
# - file: create StreamProcessor with empty dict
#   and call process_file
# - list: call third party lib and print the resulting list.

import asyncio
import logging
from typing import Annotated

import serial.tools.list_ports
import typer
from rich.console import Console
from rich.logging import RichHandler

from typing_latency import config, context, process_stream
from typing_latency.cli.status import StatusUI

# Logger — RichHandler routes warnings and errors through rich on
# stderr, keeping the styled UI on stdout free of log noise.
logger = logging.getLogger(__name__)
logging.basicConfig(
    level=logging.WARNING,
    format='%(message)s',
    handlers=[
        RichHandler(
            console=Console(stderr=True),
            show_time=False,
            show_path=False,
            markup=False,
            rich_tracebacks=False,
        )
    ],
)

# Command line parser
app = typer.Typer(
    help=__doc__,
    no_args_is_help=True,
    context_settings={
        'max_content_width': 120,
    },
)


@app.command('serial', no_args_is_help=True)
def cli_serial(
    port: Annotated[str, typer.Argument(help='Serial port to monitor.')],
    *,
    # Flags
    live: Annotated[
        bool,
        typer.Option(help='Save graph to disk every five AB transitions.'),
    ] = False,
    short: Annotated[
        bool,
        typer.Option(help='Omit que/ack graph, use shorter main graph.'),
    ] = config.GRAPH_SHORT,
    # User input strings
    app_name: Annotated[
        str,
        typer.Option('--app', help='Application typing into.'),
    ] = '',
    note: Annotated[
        str,
        typer.Option(help='Subtitle note.'),
    ] = '',
    note_b1: Annotated[
        str,
        typer.Option(help='First bottom line note.'),
    ] = '',
    note_b2: Annotated[
        str,
        typer.Option(help='Second bottom line note.'),
    ] = '',
    note_b3: Annotated[
        str,
        typer.Option(help='Third bottom line note.'),
    ] = '',
    note_b4: Annotated[
        str,
        typer.Option(help='Fourth bottom line note.'),
    ] = '',
    note_b_extra: Annotated[
        str,
        typer.Option(help='New fifth bottom line.'),
    ] = '',
    note_log: Annotated[
        str,
        typer.Option(help='Log file only note.'),
    ] = '',
) -> None:
    """Graph tests from a serial port. Log the serial, user, and host data.

    The optional app and note arguments are added to the log for
    each test and shown in the graph, except for note-log which
    is only added to the log file.
    The notes appear at the end of the listed lines.

    Adds or replaces files in the directory run from,
    for each test by the device:

    *   replaces or creates `latest.{json,png}`
    *   creates `YYYY-MM-DDTHH-MM-SS.{json,png}`
    """
    # StatusUI: for StreamProcessor and exit message.
    status = StatusUI()
    # Collect arguments, create processor, run coroutine to do work.
    try:
        user_input = context.User(
            app_name=app_name,
            note=note,
            note_b1=note_b1,
            note_b2=note_b2,
            note_b3=note_b3,
            note_b4=note_b4,
            note_b_extra=note_b_extra,
            note_log=note_log,
        )

        serial_port_processor = process_stream.StreamProcessor(
            user_input, live_graph=live, short_graph=short, status=status
        )

        asyncio.run(serial_port_processor.process_json_stream(port))

    except KeyboardInterrupt:
        status.exiting()


@app.command('list')
def cli_list_ports() -> None:
    """List the serial ports available."""
    ports = serial.tools.list_ports.comports()
    print('Serial ports present:')  # noqa: T201
    for port_ in ports:
        print(f'  {port_.device:50} {port_.description:20}')  # noqa: T201


@app.command('file', no_args_is_help=True)
def cli_file(
    path: Annotated[str, typer.Argument(help='Path to the log file.')],
    *,
    short: Annotated[
        bool,
        typer.Option(help='Omit que/ack graph, use shorter main graph.'),
    ] = config.GRAPH_SHORT,
) -> None:
    """Graph one test from a log file, as `latest.png`.

    Writes `latest.png` in the current directory and a `<name>.png`
    beside the input log file `<name>.json`.
    Repeated calls write to `<name>_n.png`.

    File should have concatenated JSON data for just one graph
    in the format created by the serial command.
    """
    # StatusUI: for StreamProcessor and exit message.
    status = StatusUI()
    # Get file stream, dispatch processing
    try:
        serial_port_processor = process_stream.StreamProcessor(
            live_graph=False, short_graph=short, status=status
        )
        serial_port_processor.process_file(path)

    except KeyboardInterrupt:
        status.exiting()


if __name__ == '__main__':
    app()
