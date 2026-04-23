# User documentation for typing latency tester

This directory is the **public-facing documentation website**, built with
Sphinx (MyST Markdown, PyData theme) and hosted on Read the Docs.

## What belongs here

- User-facing content: how to build, use, customize, and understand the tester
- Sphinx source files (`.md`, `.rst`), static assets, and `conf.py`
- Build configuration (`.readthedocs.yaml` at repo root)
- Set up notes (`READTHEDOCS_SETUP.md`)

## What doesn't belong here

- Working notes, research drafts, or review notes—those go in the
  companion repo (`/workspace-notes` in the container)
- Internal dev issues or architecture exploration
- Anything not intended for the published website

## Structure

```
docs/
  source/           Sphinx source tree
    conf.py         Sphinx configuration
    index.rst       Top-level TOC
    01_intro/       Introduction and overview
    02_build/       Build instructions
    04_use/         Usage guide
    06_examples/    Examples
    10_customize/   Customization
    20_background/  Background and theory
    _static/        CSS, images, and other static assets
  build/            Local build output (gitignored)
  READTHEDOCS_SETUP.md   RTD setup notes
```

## Tone and style

This is documentation for end users of the typing latency tester—hobbyists,
developers, and researchers. Keep language clear, direct, and accessible.
Avoid jargon that isn't defined in context.

## Building locally

```bash
uv run sphinx-build -b html docs/source /tmp/docs_out
```
