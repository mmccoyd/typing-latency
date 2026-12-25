# Installing the typing-latency graph utility

The `tlt-graph` utility is a
console command, written in Python, that reads the firmware's JSON stream
(live from USB serial or from a saved log)
and produces Altair graphs of typing latency and screen brightness.

This file covers the common install methods for the public release.
For the quick version, see the
[basic use](docs/source/04_use/basic.md) page.

## Prerequisites

-   **uv.** uv handles building the package, resolving its dependencies,
    and selecting a compatible Python — including downloading one if the
    host doesn't have it. Install from
    [docs.astral.sh/uv](https://docs.astral.sh/uv/getting-started/installation/).
-   **Python ≥ 3.14.** You don't need to install this yourself; uv will
    fetch a matching interpreter on first install.
-   **Git**, only for the `git+` source forms below.

## Pick a method

There are two ways to install, both via uv:

-   **`uv tool install`** — persistent. Puts `tlt-graph` on your PATH and
    keeps it there. Use this for ongoing testing sessions.
-   **`uvx`** (alias of `uv tool run`) — ephemeral. Resolves and runs the
    tool in one step, leaves nothing on PATH. Use this to try the tool
    once, or in a CI step that doesn't need persistence.

## Persistent install — `uv tool install`

### From PyPI

This is the form most users should use:

```bash
uv tool install typing-latency
```

### From GitHub

```bash
uv tool install git+https://github.com/mmccoyd/typing-latency.git@<tag>
```

Replace `<tag>` with the release tag you want — see the
[releases page](https://github.com/mmccoyd/typing-latency/releases)
for the current one. Without a ref, uv installs whatever `main`
currently points at, which makes upgrades unpredictable.

### After installing

Confirm the install:

```bash
tlt-graph --help
```

If your shell can't find `tlt-graph`, the uv tools `bin` directory
isn't on PATH. Find it with:

```bash
uv tool dir --bin
```

and add that path to your shell's PATH. uv prints a one-time hint
after the first `uv tool install` showing the exact line to add.

Upgrade later:

```bash
uv tool upgrade typing-latency
```

For `git+` installs, upgrades respect the original source URL. To
move to a different tag, reinstall with the new ref.

Uninstall:

```bash
uv tool uninstall typing-latency
```

## One-shot run — `uvx`

`uvx` resolves the package, runs the named entry point, and discards
the environment when the process exits (the build is cached, so a
second invocation is fast).

```bash
# From PyPI
uvx --from typing-latency tlt-graph --help

# From GitHub
uvx --from git+https://github.com/mmccoyd/typing-latency.git@<tag> \
    tlt-graph --help
```

`--from` names the package source; the trailing `tlt-graph` is the
script to run, with everything after it passed as arguments to
`tlt-graph`.

Add `--isolated` when you want to be sure no surrounding
`pyproject.toml` (for example, if you're standing in another uv
project's directory) influences resolution:

```bash
uvx --isolated \
    --from git+https://github.com/mmccoyd/typing-latency.git@<tag> \
    tlt-graph --help
```

This makes `uvx` a faithful smoke test for the `uv tool install`
path without leaving anything installed: same resolver, same build,
same entry point.

## Troubleshooting

-   **`tlt-graph: command not found` after install.** uv's bin directory
    isn't on PATH. Run `uv tool dir --bin` and add the printed path to
    your shell's PATH.
-   **Stale install after a tag move.** `uv tool upgrade` re-resolves
    from the original source; if you pinned `@<tag>` and force-moved
    that tag, uninstall and reinstall to pick up the new commit.
-   **`Could not find a version that satisfies the requirement
    tlt-protocol`.** You're installing a `git+` source with `pip`,
    and it needs a `tlt-protocol` version that isn't on PyPI. See
    [Why uv, not pip](#why-uv-not-pip).

## Why uv, not pip

The project is a uv workspace. Its `tlt-protocol` package lives in
`tlt_protocol/` next to the root `pyproject.toml` and is wired up
with:

```toml
[tool.uv.sources]
tlt-protocol = { workspace = true }

[tool.uv.workspace]
members = ["tlt_protocol"]
```

uv reads these and installs `tlt-protocol` from the in-tree path.
Plain `pip` ignores `[tool.uv.sources]` and takes `tlt-protocol` from PyPI.
For a release that's the same package, so `pip install typing-latency` works.
For a `git+` install of a commit between releases it might not be:
the commit can need a protocol version that PyPI doesn't have yet,
and pip then fails to find it.

To have pip use the in-tree package for a `git+` install,
install both packages explicitly, pointing
the inner install at the workspace subdirectory:

```bash
pip install \
    "git+https://github.com/mmccoyd/typing-latency.git@<tag>#subdirectory=tlt_protocol"
pip install \
    "git+https://github.com/mmccoyd/typing-latency.git@<tag>"
```

The uv path is strongly preferred — it's one command, it picks the
right Python version automatically, and it's how the project is
built and tested.
