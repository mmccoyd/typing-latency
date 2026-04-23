# Read the Docs Setup Notes

## Config file

`.readthedocs.yaml` is at the repo root. RTD detects it automatically on import.

Key choices:
- **Python 3.13** — used for the RTD build VM. The project pins 3.14+ for runtime,
  but the doc build can run on 3.13. Verify RTD's current supported versions at
  https://docs.readthedocs.io/en/stable/config-file/v2.html before pushing.
- **`commands` build mode** — used instead of RTD's built-in `python.install` block
  because dependencies are declared as `dependency-groups` (PEP 735), which the
  built-in installer does not support.
- **`uv sync --group docs`** — installs both the project's runtime deps and the docs
  group. Both are required: `sphinxcontrib.typer` imports `typing_latency.cli:app`
  at build time to auto-generate CLI reference docs.

## Setup phases

1. **Verify local build** — run `uv run sphinx-build -b html docs/source /tmp/docs_out`
   inside the container. Fix any errors before touching RTD.

2. **Push repo to GitHub (public)** — RTD free tier requires a public repo.
   RTD Business (paid) supports private repos if needed.

3. **Connect RTD**
   - Create account at https://readthedocs.org
   - Import the GitHub repo via OAuth
   - RTD picks up `.readthedocs.yaml` automatically
   - Trigger a manual build and watch the build log

4. **Ongoing**
   - Webhook auto-builds on push to main
   - PR preview builds available (opt-in per project settings)
   - Versioned docs: git tags (e.g. alpha.6) appear as selectable versions

<!-- spellchecker:ignore sphinxcontrib -->

