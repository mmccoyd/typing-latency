# Source for user documentation site

This holds the public user documentation site's source code,
plus notes around creating that site and generating these source files.

-   `source/` contains the Sphinx source.
    The user site covers user setup, hardware, use, and background.
    It doesn't include developer or contributor documentation.
-   Capturing example graphs is described in
    `source/_static/examples/README.md`.
-   `process_notes/` has editing workflow, tool setup, and style
    decisions used when working on this documentation.

## Building locally

Live auto-rebuild to browser localhost:8000
Useful on host mostly.

```sh
cd typing-latency
uv sync --group dev --group docs
uv run sphinx-autobuild --open-browser docs/source docs/build
```

Canonical fresh or final build check.
For page renames, static file changes, or total resets.

```sh
cd typing-latency
rm -rf docs/build
uv run sphinx-build --fresh-env docs/source docs/build
```

## Linting

```sh
cd typing-latency
vale sync
vale README_DEV.md
```


## Dependencies

-   Pikchr: see `docs/scripts/install-pikchr.sh`, which
    `.readthedocs.yaml` runs before the Sphinx build.
    The `tl-codev` container bakes pikchr from its own copy of the same
    installer; the duplication is deliberate, and
    `READTHEDOCS_SETUP.md` says why.

