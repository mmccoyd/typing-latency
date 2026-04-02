# system_arch/ — diagram source and build

This directory holds the **pikchr source** for intro diagrams and the
scripts to render them. The rendered SVGs live in `docs/source/_static/intro/`
where Sphinx picks them up.

## Files

| File | Purpose |
|---|---|
| `system_overview.pikchr` | Diagram source (pikchr language) |
| `system_overview.svg` | Local render output (intermediate) |
| `step_labels.md` | Step circle label/position reference |
| `render.sh` | Renders `.pikchr` → `.svg` and trims margins |
| `watch.sh` | File watcher — re-renders on save, copies to `_static/` |
| `pikchr_build.sh` | Builds the `pikchr` CLI from source (one-time) |

## Build pipeline

```
 ┌───────────────────────┐
 │  .pikchr source file  │   ← you edit this
 └──────────┬────────────┘
            │  render.sh
            │  (pikchr --svg-only, then margin trim)
            ▼
 ┌───────────────────────┐
 │  .svg in this dir     │   ← intermediate, gitignored eventually
 └──────────┬────────────┘
            │  cp to _static/intro/
            ▼
 ┌───────────────────────┐
 │  _static/intro/*.svg  │   ← Sphinx serves this
 └───────────────────────┘
```

## Setup (one-time)

Build the pikchr CLI tool:

```bash
cd docs/source/01_intro/system_arch
bash pikchr_build.sh
```

This downloads pikchr source from GitHub (`drhsqlite/pikchr`, tag
`version-1.0.0`), compiles it, and installs to `/usr/local/bin/pikchr`.
Requires `gcc` and `curl`.

## Render workflow

After editing a `.pikchr` file:

```bash
# 1. Render to SVG (in this directory)
bash render.sh                          # defaults: system_overview.pikchr → .svg
bash render.sh my_diagram.pikchr        # or specify input

# 2. Copy to the Sphinx static assets directory
cp system_overview.svg ../../_static/intro/
```

## Pikchr language

Pikchr is a diagram language by D. Richard Hipp (author of SQLite).
Docs: https://pikchr.org/home/doc/trunk/doc/userman.md

Key concepts used in our diagrams:
- `box`, `oval`, `line`, `arrow` — basic shapes and connectors
- Named objects (`Tester:`, `Display:`) for positioning references
- Color variables (`clr_tester_fill = 0xe8f0e8`)
- `fill`, `color`, `rad`, `thick`, `dashed`, `dotted` — styling
- Coordinates via named anchors (`.n`, `.s`, `.e`, `.w`, `.nw`, etc.)
- `at (x, y)` or relative to other objects (`at Tester.x, -0.2`)
