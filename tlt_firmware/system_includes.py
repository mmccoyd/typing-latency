"""Pass foreign include directories as -isystem, so their headers stay quiet.

Our libraries build with -Wconversion, but the framework's, SDK's, and
dependency libraries' headers warn under it from inside our own
translation units. GCC skips warnings in system headers, and ignores -I
for a directory also given with -isystem, so adding -isystem for each
foreign directory is enough.

All of them move, not some: GCC searches every -I directory before any
-isystem one, so a partial move reorders the search. Adafruit's TinyUSB
must stay ahead of the Pico SDK's own copy, from the framework's response
files, or both copies get included. So the order kept is the one GCC used
before: CPPPATH, then the response files' -iwithprefixbefore entries.

Use: Call as `"extraScript": "../../system_includes.py"` in a library's
library.json.
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

# Linter: An SCons script, not a module: SCons injects Import and env.
# ruff: noqa: F821, INP001

# Annotations unevaluated: Environment is imported for type checking only
from __future__ import annotations

from pathlib import Path
from typing import TYPE_CHECKING

if TYPE_CHECKING:
    from SCons.Environment import Base as Environment

Import('env')

_project = Path(env.subst('$PROJECT_DIR')).resolve()
_libdeps = _project / '.pio'
# Our CCFLAGS entry, expanding to _system_includes
_OWN_FLAG = '$TLT_SYSTEM_INCLUDES'


def _is_foreign(path: Path) -> bool:
    """Outside the project, or a downloaded dependency under .pio/."""
    return not path.is_relative_to(_project) or path.is_relative_to(_libdeps)


# Linter: SCons only calls a callable naming exactly these four parameters.
def _system_includes(
    target: object,  # noqa: ARG001
    source: object,  # noqa: ARG001
    env: Environment,
    for_signature: bool,  # noqa: ARG001, FBT001
) -> list[str]:
    """-isystem for each foreign CPPPATH entry, at command-line time.

    Deferred because an extraScript runs before PlatformIO prepends the
    dependency libraries' include dirs, such as SPI's and TinyUSB's,
    so CPPPATH is only complete once SCons expands the command.
    """
    flags = []
    for entry in env.get('CPPPATH', []):
        path = Path(env.subst(str(entry))).resolve()
        if _is_foreign(path):
            flags.append(f'-isystem{path}')
    return flags + _response_file_includes(env)


def _response_file_includes(env: Environment) -> list[str]:
    """-isystem for each -iwithprefixbefore dir in the @file flags."""
    # Skipping our own entry, whose expansion would recurse into here
    ccflags = [
        env.subst(str(flag))
        for flag in env.get('CCFLAGS', [])
        if flag != _OWN_FLAG
    ]
    prefixes = [
        f[len('-iprefix') :] for f in ccflags if f.startswith('-iprefix')
    ]
    if not prefixes:
        return []

    # The response files list framework dirs relative to -iprefix
    flags = []
    for flag in ccflags:
        if not flag.startswith('@'):
            continue
        for token in Path(flag[1:]).read_text().split():
            if token.startswith('-iwithprefixbefore'):
                rel = token[len('-iwithprefixbefore') :]
                flags.append(f'-isystem{prefixes[-1]}{rel}')
    return flags


env['TLT_SYSTEM_INCLUDES'] = _system_includes
env.Append(CCFLAGS=[_OWN_FLAG])
