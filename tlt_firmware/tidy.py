"""Run clang-tidy on the firmware with the checks in `.clang-tidy`.

clang-tidy needs to know how each file is compiled, and the firmware
compiles two ways: on the host for `tlt_common`, `tlt_native`, and the
tests, and with the Arm cross compiler for `tlt_device` and `src/`.
This script has PlatformIO write a compile database for each way a
requested file needs, then runs clang-tidy against the matching one.

PlatformIO writes a database to `compile_commands.json` unless told
otherwise, and that file is the editor's.
A small build script points each one under `.pio/tidy/` instead,
so the editor's database is never replaced or missing, even briefly.

Use, from anywhere:

    python3 tlt_firmware/tidy.py                 # every source file
    python3 tlt_firmware/tidy.py <file.cpp> ...  # only these

Exits nonzero if any file has a finding or fails to parse.
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

# Linter: A command-line script, not a module: it prints its report,
# and runs fixed developer tools found on PATH.
# ruff: noqa: INP001, T201, S603, S607

from __future__ import annotations

import argparse
import json
import os
import shlex
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent
WORK = ROOT / '.pio' / 'tidy'

# The build script PlatformIO runs to write a database where it's told.
DB_PATH_VAR = 'TLT_TIDY_COMPILEDB'
DB_PATH_SCRIPT = f"""\
import os
Import('env')
env.Replace(COMPILATIONDB_PATH=os.environ['{DB_PATH_VAR}'])
"""

# The PlatformIO environment each way of compiling is read from.
NATIVE_ENV = 'native_test'
DEVICE_ENV = 'pimoroni_tiny2350'

# Source trees, by the way they compile. Vendored `extern/` is skipped.
NATIVE_TREES = ('lib/tlt_common/src', 'lib/tlt_native/src', 'test')
DEVICE_TREES = ('lib/tlt_device/src', 'src')


def main() -> int:
    """Check the requested files, or all of them, and report findings."""
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('files', nargs='*', type=Path, help='.cpp files')
    args = parser.parse_args()

    # Sort the files by which database describes them
    native, device = split_by_build(args.files or all_sources())
    if not native and not device:
        print('tidy: no firmware .cpp files to check', file=sys.stderr)
        return 1

    # Make only the databases the files need
    native_db = make_database(NATIVE_ENV) if native else None
    device_db = make_database(DEVICE_ENV) if device else None

    # One clang-tidy per file, each with its own database's arguments
    jobs: list[tuple[Path, list[str]]] = []
    if native_db:
        # Most tests have no database entry, and they include from test/
        extra = ['--extra-arg-before=-Itest']
        jobs += [(f, ['-p', str(native_db), *extra]) for f in native]
    if device_db:
        extra = cross_compiler_args(device_db)
        jobs += [(f, ['-p', str(device_db), *extra]) for f in device]

    with ThreadPoolExecutor(max_workers=os.cpu_count()) as pool:
        failed = sum(pool.map(lambda job: run_tidy(*job), jobs))

    print(f'tidy: {len(jobs)} files checked, {failed} with findings')
    return 1 if failed else 0


def all_sources() -> list[Path]:
    """Return every `.cpp` file of this project's own code."""
    found: list[Path] = []
    for tree in NATIVE_TREES + DEVICE_TREES:
        found += sorted((ROOT / tree).rglob('*.cpp'))
    return found


def split_by_build(files: list[Path]) -> tuple[list[Path], list[Path]]:
    """Return the files as (native, device), each relative to the root.

    A file that isn't a `.cpp` under one of the source trees is named
    and skipped: clang-tidy reaches a header through a file including it.
    """
    native: list[Path] = []
    device: list[Path] = []
    for file in files:
        # The databases name files relative to the firmware root
        path = file.resolve()
        rel = path.relative_to(ROOT) if path.is_relative_to(ROOT) else None
        if rel is None or path.suffix != '.cpp' or 'extern' in rel.parts:
            print(f'tidy: skipping {file}', file=sys.stderr)
        elif rel.as_posix().startswith(DEVICE_TREES):
            device.append(rel)
        elif rel.as_posix().startswith(NATIVE_TREES):
            native.append(rel)
        else:
            print(f'tidy: skipping {file}', file=sys.stderr)
    return native, device


def make_database(env: str) -> Path:
    """Have PlatformIO write `env`'s database, and return its directory."""
    home = WORK / env
    home.mkdir(parents=True, exist_ok=True)
    script = WORK / 'compiledb_path.py'
    script.write_text(DB_PATH_SCRIPT)

    # PlatformIO adds this script to the ones `platformio.ini` lists
    build_env = os.environ | {
        'PLATFORMIO_EXTRA_SCRIPTS': f'pre:{script}',
        DB_PATH_VAR: str(home / 'compile_commands.json'),
    }
    subprocess.run(
        ['pio', 'run', '-e', env, '--target', 'compiledb', '--silent'],
        cwd=ROOT,
        env=build_env,
        check=True,
    )
    return home


def cross_compiler_args(database: Path) -> list[str]:
    """Return the clang-tidy arguments that stand in for the cross compiler.

    clang doesn't know where GCC's Arm toolchain keeps its standard
    library, so ask the compiler the database names for its include
    directories, with the same `-m` flags, since they select the variant.
    """
    entries = json.loads((database / 'compile_commands.json').read_text())
    command = shlex.split(entries[0]['command'])
    compiler = command[0]
    machine = [flag for flag in command if flag.startswith('-m')]

    # GCC lists its search directories on stderr when preprocessing verbosely
    listing = subprocess.run(
        [compiler, *machine, '-E', '-x', 'c++', '-', '-v'],
        stdin=subprocess.DEVNULL,
        capture_output=True,
        text=True,
        check=True,
    ).stderr
    start = listing.index('#include <...> search starts here:')
    end = listing.index('End of search list.')
    dirs = [line.strip() for line in listing[start:end].splitlines()[1:]]

    args = ['--extra-arg=--target=arm-none-eabi']
    args += [f'--extra-arg=-isystem{Path(d).resolve()}' for d in dirs]
    return args


def run_tidy(file: Path, database_args: list[str]) -> bool:
    """Run clang-tidy on one file, print what it found, and return if any."""
    result = subprocess.run(
        [
            'clang-tidy',
            '--quiet',
            '--warnings-as-errors=*',
            *database_args,
            str(file),
        ],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=False,
    )
    if result.returncode:
        print(result.stdout + result.stderr, end='')
    return bool(result.returncode)


if __name__ == '__main__':
    sys.exit(main())
