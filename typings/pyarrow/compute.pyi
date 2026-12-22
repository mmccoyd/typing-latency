"""Minimal local stub for pyarrow.compute — surface used by typing_latency only."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from typing import Any

from . import Array

def add(left: object, right: object) -> Array[Any]: ...
def divide(left: object, right: object) -> Array[Any]: ...
