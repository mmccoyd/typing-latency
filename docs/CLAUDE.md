# Documentation site

The public-facing documentation website: Sphinx (MyST Markdown, PyData
theme), hosted on Read the Docs.

## What belongs here

- User-facing content: how to build, use, customize, and understand the tester
- Sphinx source files (`.md`, `.rst`), static assets, and `conf.py`
- Diagram sources beside the page that uses them, in a folder named for
  the topic, with any drawing spec and shared `include/` chunks alongside;
  `source/01_intro/refresh/` is the pattern.
  The user page says what each drawing shows;
  the folder says how it's drawn.
- Build configuration (`.readthedocs.yaml` at repo root)
- Configuration and tooling notes (`READTHEDOCS_SETUP.md`,
  `TOOLING_DIAGRAMS.md`, `TOOLING_PROSE.md`)
- Contributor guidelines for editing these pages (`process_notes/`):
  the settled process, not the working out of it.
- Notes on capturing any images used.

## What doesn't belong here

- Working notes, research drafts, or review notes—those go in the
  maintainer's companion notes repository.
- Internal dev issues or architecture exploration
- Anything that's neither site content nor guidance for producing it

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
    20_background/  Background and theory
    _ext/           Sphinx extensions (the `pikchr` directive)
    _static/        CSS, images, example logs, and other static assets
    _templates/     Layout override (the home page's browser title)
  build/            Local build output (gitignored)
  scripts/          Build helpers (the Read the Docs pikchr install)
  process_notes/    Guidelines for editing the pages
  README.md         Local build and preview commands, conventions
  READTHEDOCS_SETUP.md   RTD setup notes
  TOOLING_DIAGRAMS.md    How diagrams are built
  TOOLING_PROSE.md       Prose linters and their word lists
```

## Tone and style

This is documentation for end users of the typing latency tester:
hobbyists, developers, and researchers.
Keep language clear, direct, and accessible.
Avoid jargon that isn't defined in context.

## Building locally

```bash
uv run --group docs sphinx-build docs/source /tmp/docs_out
```
