# Docs developer notes

The `source/` folder contains the Sphinx source for the project's
public documentation website. The site covers user setup, hardware,
use, and background — it doesn't include developer or contributor
documentation.

See `process_notes/` for editing workflow, tool setup, and style
decisions used when working on this documentation.


## Building locally

Auto-rebuild to browser localhost:8000

```sh
cd typing-latency
uv sync --group dev --group docs
uv run sphinx-autobuild --open-browser docs/source docs/build
```

Fresh build

```sh
cd typing-latency
rm -rf docs/build
uv run sphinx-build -E docs/source docs/build
```

## Linting

```sh
cd typing-latency
vale sync
vale README_DEV.md
```


## Dependencies

-   Pikchr: see `.devcontainer/scripts/install_pikchr.sh`
