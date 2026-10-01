# Document tree for the fake computer

This folder describes the role, building, and implementation
of the fake computer.
It's built with Sphinx for cleaner organization and diagrams.

## Building the docs locally

Live auto-rebuild to browser localhost:8001.
Useful on the host mostly.

```sh
cd typing-latency
uv sync --group dev --group docs
uv run sphinx-autobuild --open-browser --port 8001 \
    tlt_fake_computer/docs tlt_fake_computer/docs/build
```

Canonical fresh or final build check.
For page renames, static file changes, or total resets.

```sh
cd typing-latency
rm -rf tlt_fake_computer/docs/build
uv run sphinx-build --fresh-env tlt_fake_computer/docs \
    tlt_fake_computer/docs/build
```
