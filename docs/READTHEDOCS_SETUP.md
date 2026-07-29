# Read the Docs setup notes

How the hosted documentation build is configured, what it needs on the build
machine, and how to reproduce it locally.
Read the Docs clones this repo alone and builds it in its own VM, with none of
the project's development container tooling, so everything the docs build
touches has to be bootstrappable from this repo.

## Config file

`.readthedocs.yaml` is at the repo root. RTD detects it automatically on import.

Key choices:

-   **Python 3.13** — used for the RTD build VM. The project pins 3.14+ for
    runtime, but the doc build can run on 3.13. Verify RTD's current supported
    versions at https://docs.readthedocs.io/en/stable/config-file/v2.html
    before pushing.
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

## Why the pikchr installer lives in this repo

The development container bakes pikchr in from its own copy of the same
installer, at `scripts/tool_installs/pikchr.sh` in the container's tree, so a
container build never runs the copy under `docs/scripts/`.
This repo keeps its own copy anyway, because the RTD build has no container.
A docs build that reached into the container repo for a tool would couple the
published documentation to a repository that has nothing to do with the
product, and would break the moment that repository moved.

The two copies are identical apart from their header comments.
When bumping the pinned commit or its checksums, change both.

## Setup phases

1.  **Verify local build** — run the build the way RTD does, so a missing build
    dependency surfaces here rather than in the RTD log:

    ```sh
    bash docs/scripts/install-pikchr.sh "$HOME/.local/bin"
    uv sync --group docs
    PATH="$HOME/.local/bin:$PATH" uv run sphinx-build -b html docs/source /tmp/docs_out
    ```

    Fix any errors before touching RTD.

2.  **Push repo to GitHub (public)** — RTD free tier requires a public repo.
    RTD Business (paid) supports private repos if needed.

3.  **Connect RTD**

    -   Create account at https://readthedocs.org
    -   Import the GitHub repo via OAuth
    -   RTD picks up `.readthedocs.yaml` automatically
    -   Trigger a manual build and watch the build log

4.  **Ongoing**

    -   Webhook auto-builds on push to main
    -   PR preview builds available (opt-in per project settings)
    -   Versioned docs: git tags (for example alpha.6) appear as selectable
        versions

<!-- spellchecker:ignore sphinxcontrib -->
