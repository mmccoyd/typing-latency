# System architecture diagram source code

This is the **Pikchr source** for the system architecture diagrams.
Diagrams are rendered automatically at Sphinx build time by the
`pikchr_directive` extension—no manual render-and-copy step is needed.

See `docs/TOOLING_DIAGRAMS.md` for the full tooling rationale and build
pipeline.

## Files

| File | Purpose |
|---|---|
| `system_overview.pikchr` | Diagram source (Pikchr language) |
| `colors.pikchr` | Shared color variables, included first |
| `light_sensor.pikchr` | Sensor beside the light source, with step 10 |
| `tester_side.pikchr` | Tester, its markers, clocks, sensor wire, and USB cable |
| `clock.pikchr` | One clock face, included once per clock |
| `step_labels.md` | Step circle label/position reference |

The chunks are shared with the fake computer's diagram,
`tlt_fake_computer/docs/01_overview/fake_overview.pikchr`,
through `#include` lines that the extension expands before rendering.
Each chunk's header comment names what it expects to exist already
(objects such as `Display`, variables such as `tester_x`)
and what it defines.
See `docs/TOOLING_DIAGRAMS.md` for how includes work.

## Workflow

1. Edit the `.pikchr` file
2. Run `uv run --group docs sphinx-build -b html docs/source /tmp/docs_out`
    (or use `sphinx-autobuild` for live reload)
3. Commit only the `.pikchr` source

### Quick local preview (without Sphinx)

```bash
python3 docs/source/_ext/pikchr_directive.py docs/source/01_intro/system_arch/system_overview.pikchr preview.svg
# Open preview.svg in a browser
```

## Pikchr language

Pikchr is a diagram language.
Docs: https://pikchr.org/home/doc/trunk/doc/userman.md

Key concepts used in our diagram:
- `box`, `oval`, `line`, `arrow`—basic shapes and connectors
- Named objects (`Tester:`, `Display:`) for positioning references
- Color variables (`clr_tester_fill = 0xe8f0e8`)
- `fill`, `color`, `rad`, `thick`, `dashed`, `dotted`—styling
- Coordinates via named anchors (`.n`, `.s`, `.e`, `.w`, `.nw`, etc.)
- `at (x, y)` or relative to other objects (`at Tester.x, -0.2`)
- No forward references—define objects before referencing them
- `ljust` must precede `color` on text lines.

