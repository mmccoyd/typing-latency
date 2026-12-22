"""Package command line entry point for the graph and log utility."""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-Identifier: MIT

# pylint: disable=invalid-name

from .cli import app

app(prog_name='typing-latency')
