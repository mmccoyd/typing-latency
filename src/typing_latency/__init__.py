"""Generates latency and brightness graphs from tester's serial output.

The brightness graph allows checking if the reported latencies make sense
or if something odd happened during the test.

If run during a latency test,
it creates or updates an image file `latest.png` in the current directory
with a brightness vs time graph for each ab transition.
It stores data in `latest.json` beside that.

The `latest.png` file provides a detailed look into the latest test
if it is kept visible in an image viewer that auto-refreshes.

At the end of each test run it copies those files to
`YYYY-MM-DDTHH-MM-SS.{json,png}`.

It reads from a serial port, processes its JSON documents, saves them to a log file,
and creates and saves an Altair chart of each testing run.


# Methods

- `cli_serial`: Listens to serial port and creates graphs and logs.
- `cli_file`: Creates a graph from a serial-port log file.
- `cli_list_ports`: Lists the serial ports present.
"""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-Identifier: MIT

from .cli import cli_file, cli_list_ports, cli_serial

__all__ = ['cli_file', 'cli_list_ports', 'cli_serial']
