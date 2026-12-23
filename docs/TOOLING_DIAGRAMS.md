# Tooling for diagrams

This project uses **Pikchr** for technical diagrams in the documentation.
This file records the choice, the alternatives considered, and the build
pipeline.

## Why Pikchr

The documentation diagrams show the **physical layout** of the tester
system — where devices sit, how cables connect, which software runs where.
The spatial arrangement carries meaning: the tester is on the left, the
computer on the right, the USB cable between them, and numbered step
circles mark the data flow.

Pikchr gives explicit control over every coordinate, anchor, and offset.
That makes it a natural fit for diagrams where **geometry matters**, not
just topology.

Pikchr is a descendant of the PIC language by Brian Kernighan, maintained by
Richard Hipp (author of SQLite). It compiles to a single C file with
no runtime dependencies.

## Alternatives considered

| Tool | Strength | Why not (for our use) |
|------|----------|----------------------|
| Mermaid | Quick flowcharts, sequence diagrams | The autolayout fights precise spatial arrangement |
| PlantUML | UML, sequence diagrams | Same; Java dependency |
| D2 | Clean autolayout, good styling | Control of layout is limited; can't pin positions |
| Graphviz/DOT | Graph layout | `pos=` overrides exist but are painful for complex diagrams |
| TikZ/LaTeX | Full control, publication quality | LaTeX dependency; verbose syntax; overkill for our needs |

**When to reach for an autolayout tool:** If a future diagram is about
message flow, state transitions, or entity relationships — where topology
matters more than spatial layout — Mermaid or D2 would be the better
choice. Different diagram, different tool.

## Build pipeline

Diagrams are rendered at Sphinx build time by a local extension
(`docs/source/_ext/pikchr_directive.py`).
No pre-rendered SVGs need to be committed.

```
 Developer edits .pikchr source
     │
     │  sphinx-build (or sphinx-autobuild)
     │  └─ pikchr_directive extension
     │     └─ splice in #include chunks
     │     └─ pikchr CLI: .pikchr → SVG
     │     └─ margin trim (viewBox rewrite)
     │     └─ inline SVG in HTML output
     ▼
 Published docs with diagram
```

## Why an extension

A Sphinx extension simplifies the development auto-rebuild chain,
at the cost of building the small extension.
That cost seems small given what else the docs build does,
and most of the extra code would be needed even if it weren't
packaged in an extension.

### Where things live

| Path | Purpose |
|------|---------|
| `docs/source/01_intro/system_arch/*.pikchr` | Diagram source and the chunks it shares |
| `docs/source/01_intro/refresh/` | Brightness-trace sketches for the refresh page, with their drawing spec and an `include/` of shared chunks |
| `tlt_fake_computer/docs/01_overview/fake_overview.pikchr` | The fake computer's diagram, built from the same chunks |
| `docs/source/_ext/pikchr_directive.py` | Sphinx extension |
| `docs/scripts/install-pikchr.sh` | Builds the Pikchr CLI from source |
| `.readthedocs.yaml` | Calls install script before sphinx-build |

### Directive usage

File reference (for larger diagrams kept in separate files):

````markdown
```{pikchr} 01_intro/system_arch/system_overview.pikchr
:alt: System overview diagram
:align: center
```
````

Inline content (for small diagrams):

````markdown
```{pikchr}
:alt: Simple example
arrow; box "Hello!"; arrow
```
````

The path is relative to `docs/source/`.

A caption makes the diagram a numbered figure, as `{figure}` does,
and a name lets `` {numref} `` point at it.
The YAML option block lets long alt and caption text wrap in the source:

````markdown
```{pikchr} 01_intro/refresh/ideal.pikchr
---
align: center
name: fig-ideal-model
alt: >-
  Eighteen traces stepping from bright to dark,
  spread evenly across one refresh interval.
caption: >-
  With an ideal model of the monitor's refresh interval,
  the presses span it evenly.
---
```
````

Without a caption the diagram renders inline, unnumbered, as before.

## Sharing chunks between diagrams

Pikchr has no include facility,
so the extension adds a one-line form, resolved relative to the file
that contains it:

```
#include colors.pikchr
```

The chunk is spliced in at that line before rendering.
Plain Pikchr reads the line as a comment,
so a chunk file still parses on its own; it just lacks the objects the
chunk would have defined.
Includes nest: `tester_side.pikchr` pulls in `clock.pikchr` twice,
setting the clock's variables before each include.

Two things follow from the no-forward-reference rule.
The position of an include line is the drawing order,
so a chunk that uses `Display` must come after `Display` is defined.
And a chunk's contract is its header comment:
what it expects to exist already and what it defines.

The user docs' system overview and the fake computer's diagram share
the colors, the light sensor, the tester with its markers and clocks,
and the clock face.
The fake's includes reach across the repo with `../../../docs/source/…`
paths.
Sphinx rebuilds a page when any chunk it includes changes.
The error line numbers count the expanded text, not the file,
but the error also quotes the offending line,
which is enough to find it.

Pikchr does have macros, `define name { … }` called as `name(a, b)`
with `$1` to `$9`, and the refresh sketches lean on them for repeated
traces.
Arguments paste in as text, so a macro body writes `($1)` wherever an
argument might be an expression.
The chunk README in `docs/source/01_intro/refresh/include/` lists that
and the other pikchr behaviors those sketches rely on.

## Adding a new diagram

1. Create a `.pikchr` file in the appropriate content directory
   (for example, `docs/source/01_intro/system_arch/new_diagram.pikchr`)
2. Reference it from a `.md` file with the `{pikchr}` directive
3. Run `uv run --group docs sphinx-build -b html docs/source /tmp/docs_out`
   to verify
4. Commit only the `.pikchr` source — no SVGs needed

### Local preview without Sphinx

The extension module doubles as a standalone CLI:

```bash
python3 docs/source/_ext/pikchr_directive.py input.pikchr output.svg
# or to stdout:
python3 docs/source/_ext/pikchr_directive.py input.pikchr
```

## Pikchr language reference

- User manual: https://pikchr.org/home/doc/trunk/doc/userman.md
- Key concepts used in our diagrams:
  - `box`, `oval`, `line`, `arrow` — shapes and connectors
  - Named objects (`Tester:`, `Display:`) for anchored positioning
  - Color variables (`clr_fill = 0xe8f0e8`)
  - `.n`, `.s`, `.e`, `.w`, `.nw` etc. — named anchors on objects
  - No forward references — objects must be defined before use
  - `ljust` must precede `color` on text lines

<!-- spellchecker:ignore Kernighan, Hipp -->

