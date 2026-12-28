# Read the Docs setup notes

Describes how the Read the Docs build is configured,
what it needs on the build machine, and how to reproduce it locally.
Read the Docs clones this repo alone and builds it in its own VM, with none of
the project's development container tooling, so everything the docs build
touches has to be bootstrappable from this repo.

## Config file

`.readthedocs.yaml` is at the repo root. RTD detects it automatically on import.

Key choices:

-   **Python 3.14** — used for the RTD build VM.
    The project pins 3.14+ for runtime.
    The RTD build image sets its own Python, and it now offers 3.14.
    Verify RTD's current supported versions,
    at https://docs.readthedocs.io/en/stable/config-file/v2.html
    under `build.tools.python`,
    before changing it.
-   **`commands` build mode** — used instead of RTD's built-in `python.install`
    block because dependencies are declared as `dependency-groups` (PEP 735),
    which the built-in installer doesn't support.
-   **`uv sync --group docs`** — installs both the project's runtime deps and
    the docs group. Both are required: `sphinxcontrib.typer` imports
    `typing_latency.cli:app` at build time to auto-generate CLI reference docs.
    The sync also needs `tlt_protocol/` present on disk, since it's a uv
    workspace member rather than a registry dependency.
-   **`docs/scripts/install-pikchr.sh`** — builds the pikchr CLI from pinned
    source into `$HOME/.local/bin` before Sphinx runs. The `pikchr` directive in
    `docs/source/_ext/` shells out to that binary, and pikchr isn't installable
    from PyPI. RTD's `ubuntu-24.04` image supplies the gcc the build needs.

## Why the `pikchr` installer lives in this repo

This repository supplies the RTD servers with the `pikchr` install,
as the RTD servers get only this repository as their input.

The companion `tl-codev` development container bakes `pikchr` in
from its own copy of the same installer,
in that repository's `/container/scripts/tool_installs/pikchr.sh`,
so `tl-codev` never runs the copy under `docs/scripts/`.

The two copies are identical apart from their header comments.
When bumping the pinned commit or its checksums, change both.

## Reproducing the build locally

Run the build the way RTD does,
so a missing build dependency surfaces here rather than in the RTD log:

```sh
bash docs/scripts/install-pikchr.sh "$HOME/.local/bin"
uv sync --group docs
PATH="$HOME/.local/bin:$PATH" uv run sphinx-build -b html docs/source /tmp/docs_out
```

## How the project is connected

-   The repository was imported through RTD's GitHub app.
    RTD's free tier needs the repository to be public.
    RTD picked up `.readthedocs.yaml` without further setup.
-   The site serves at `https://typing-latency.readthedocs.io/`,
    with pages under `/en/<version>/`.
    `README.md`, the issue templates, the release footer,
    and `pyproject.toml` all link to that host,
    and their deep links carry the `/en/latest/` prefix.
-   `latest` is the only active version, and the default one.
    It rebuilds on every push to `main`,
    so a pushed docs edit is live ahead of any release.
-   A release tag doesn't get its own version.
    RTD lists each tag but leaves it inactive,
    so the docs for a release are `latest` as it stood at that tag.
    Activating a tag on RTD's "Versions" tab,
    or an automation rule matching `v*`, would build one per tag.
    Neither is set while every link points at `latest`.
-   A failed build shows only in RTD's build list,
    so check it after a push that matters, such as a release.

<!-- spellchecker:ignore sphinxcontrib -->
