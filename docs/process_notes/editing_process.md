# Prose editing process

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

## Tools

All tools run from the `docs/` directory.

### CSpell

Catches common misspellings in source files.

```sh
cspell source/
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
