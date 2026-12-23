# Prose editing process

Guidance, steps, and tools for editing the documentation.

## Style guide

American English. Google Developer Documentation Style Guide as the
primary reference, with these specific choices:

- Oxford (serial) comma
- Sentence case for headings
- Contractions used (friendlier tone)
- Present tense for reliable system behaviors
- Active voice preferred; passive is acceptable when the data or
  thing acted upon is the natural subject
- "app" not `application` in prose
- "Wi-Fi" not `WiFi`
- First-person plural ("we", "our") kept for authorial voice
  describing what the project does or found; converted to "you"
  for instructional steps directed at the reader
- Ordinal numerals (2nd, 3rd) kept as numerals in technical
  wiring contexts
- Acronyms (ASCII, AVR, AWG, PVC) not spelled out on first use;
  audience is expected to know them
- "above" preferred over "preceding" (less formal, fits the tone)

## Figures and alt text

Graph images use `{figure}`, not `{image}`.
A figure adds a visible caption, links the image to its full-size copy
without a hand-written `:target:`, and can be numbered and referenced.

-   **The caption** says what the image demonstrates, in the section's terms.
    It's page text, so the linters check it and search indexes it.
-   **The alt** describes what's visible that the caption and prose don't
    say. It replaces the image, so it carries no markup: backticks land
    literally in the attribute.
-   **The page prose carries the shared structure.** The three graph panels
    are described once per page by `01_intro/_graph_structure.md`, so each
    alt is a delta about that graph rather than a re-description of the
    layout. The landing page is the exception, having no prose to carry it.
-   **Give every figure a `:name:`.** Without one, Sphinx generates a
    positional anchor, `id1` or `id2`, that shifts when a figure is added
    above it.
-   Distinct images need distinct alt. Identical alt on different images
    tells a screen-reader user that the pages are interchangeable.
    Two shots of the same subject are the exception: the XIAO and QT Py
    pages photograph one breadboard, so their alts differ only in the
    board name.

**Instructional photos carry content of their own.**
Ask what a reader is trying to *do* with the image, not what it looks like.
The board wiring photos are the case in point.
A wiring list entry like `Analog A2: 5th pin down` gives a position on the
*board*.
The photo gives position on the *breadboard*: which column a button sits in,
whether a wire routes inside or outside it, and how many rows below the board
pins the resistor lies.
That's different information, and the alt is the only place it exists.

The test that catches this is to read the alt as someone who can't see the
photo and is trying to build the thing.
It rejects `red, green, and black wires`, which is identical across all five
board pages, unusable for locating anything, and already stated once in the
prose on the build landing page.
It asks instead for `the power and analog wires route around the outside of
the button columns`.

So before deciding an alt can be short, check that the surrounding text
really does carry the content.
Where it does, as with the graph panels, the alt is a delta.
Where it doesn't, the alt does the work.

Numbering is on in `conf.py`, and only a `{figure}` with a caption is
numbered, so every `{image}` is left alone:

```python
numfig = True
numfig_format = {'figure': 'Fig. %s:'}
```

Cross-reference with the explicit-text form, ``{numref}`Fig. %s <fig-tidy>` ``.
A bare ``{numref}`fig-tidy` `` renders through `numfig_format` and drags the
caption colon into the sentence, giving "of Fig. 1:."

**Wrap long alt text with the YAML option block.**
MyST's `:alt: value` form takes a single line.
Continuation lines fall through to the directive body, which `{image}` doesn't
accept, so MyST warns "Has content, but none permitted" and silently drops
them, publishing only the first line.
Use the `---` block instead, with `>-` folding the lines into one string:

````markdown
```{image} /_static/building/tiny_2350_wired.jpeg
---
class: dark-light
width: 300px
align: center
alt: >-
  The Pimoroni Tiny 2350 sits across the center channel of a quarter-size
  breadboard, USB connector at the top.
---
```
````

A `{figure}` caption still follows the closing `---` as directive content,
and inline `{pikchr}` source does too.
Folding joins the lines with a space, so don't break a word across lines:
`quarter-` and `size` become `quarter- size`.
This is MyST-specific. In `.rst` files an indented continuation under `:alt:`
works, which is why `index.rst` can wrap without the block.

Files named `_name.md` are include fragments, pulled in with `{include}`.
The `**/_*.md` entry in `exclude_patterns` keeps Sphinx from also building
each one as an orphan page.

To confirm no image lost its alt, check the build rather than the source:

```sh
uv run --group docs sphinx-build -q --fresh-env docs/source /tmp/docs_out
grep -rho '<img[^>]*>' /tmp/docs_out --include='*.html' | awk '!/alt="[^"]+"/'
```

## Tools

All tools run from the repo root.

### CSpell

Catches common misspellings in source files.

```sh
cspell docs/source/
```

Config in `.config/cspell.json` skips the `build/` directory.

### Vale

Enforces Google style guide rules. Run after CSpell.

```sh
vale sync          # first time, or after deleting .vale/styles/
vale docs/source/ --glob='*.md'
```

Config in `.vale.ini`.
Downloaded styles in `.vale/styles/` are gitignored—restore with `vale sync`.
Install: download binary from `github.com/errata-ai/vale` releases.

**Known false positives to ignore:**

- `Google.Colons` on label patterns like `SAMD21: These would...`
  or bold section labels like `**1/4"**: The tubing...`
- `Google.OxfordComma` on compound subjects (two-item, not a list)
- `Google.Quotes` on inch marks (`"`) and technical strings in quotes
  where punctuation outside is intentional

### Manual pass (Sonnet)

Targeted fixes for issues tools don't catch: fragments, ambiguous
pronouns, parallel structure, imprecise phrasing. Work file by file
through `source/`, committing after each logical group.

### Meaning and coherence pass (Opus)

Higher-level review: does the narrative arc hold, do sections
contradict each other, does the intro set up the right expectations,
is terminology consistent across the whole site. Use Opus for this
pass—it holds more context and reasons better about document-level
structure.

## Suggested order

1. `cspell`—mechanical, apply fixes directly
2. `vale`—rule-based, apply most fixes, review false positives
3. Sonnet manual pass—clarity and correctness
4. Opus coherence pass—meaning and structure
