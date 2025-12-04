"""Tell PlatformIO to include Toolchain paths in compile_commands"""

# SPDX-FileCopyrightText: 2025 Michael McCoyd
# SPDX-License-identifier: MIT

Import("env")

# include toolchain paths
env.Replace(COMPILATIONDB_INCLUDE_TOOLCHAIN=True)
