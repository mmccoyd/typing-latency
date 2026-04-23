# Prose tooling

This project uses three complementary linters to keep the documentation
prose consistent and readable: **Vale**, **Harper**, and **LTeX-plus**.
This file records the choice, what each tool catches, where each one is
configured, and how to wire them into an editor.

For the editing **process** (CSpell first, Vale second, manual passes
after) see `docs/process_notes/editing_process.md`. For the **style guide**
itself (sentence case, Oxford comma, "app" not `application`) see the
top of that same file. This file is about *tools*, not workflow or style.

## Why three tools

Each catches a different class of issue, and each is best in its niche.
Running all three in the editor is roughly free; we keep them all rather
than picking one.

| Tool | Best at | Source of truth |
|---|---|---|
| Vale | Style-guide rules (Google dev docs guide): sentence-case headings, contractions, voice, terminology | YAML rules under `.vale/styles/` |
| Harper | Lightweight grammar and usage: pronoun agreement, repeated words, hedging, inflection | Built-in linter set, English-specific |
| LTeX-plus | Deeper grammar via LanguageTool: tense, agreement, register, picky stylistic rules | LanguageTool rule database |

Overlap is small. When two tools flag the same issue, that's a strong
signal it's worth fixing. When only one flags it, it's still usually
worth a look.

## Where each one is configured

| Tool | Project file(s) | Notes |
|---|---|---|
| Vale | `.vale.ini`, `.vale/styles/Google/` | `vale sync` restores the gitignored Google styles |
| Harper | `.config/harper-ls/harper-ls.json`, `.config/harper-ls/dictionary.txt` | Editor LSP integrations read these on attach |
| LTeX-plus | `.ltex/ltex.dictionary.en-US.txt`, `.ltex/ltex.disabledRules.en-US.txt`, `.ltex/ltex.hiddenFalsePositives.en-US.txt` | Loaded by `ltex_extra.nvim` (or any LTeX integration that respects the convention) |

The Harper config disables the `UseTitleCase` linter, because Vale's
Google style enforces sentence-case headings — having both flag the same
text in opposite directions would be noise. The harper-ls JSON shape is:

```json
{
  "linters": {
    "UseTitleCase": false,
    "SentenceCapitalization": true
  },
  "markdown": { "IgnoreLinkTitle": true }
}
```

Rule keys inside `linters` are **PascalCase** — that's the canonical
rule-name form in Harper v2.0's `harper-core`, and harper-ls silently
drops unknown keys, so a snake_case `use_title_case` entry is ignored
and the linter runs with its default (`true`). 

There is a separate `harper-cli` debugging tool, not a full CI tool.
It can be used as `harper-cli config`
to list every rule with its default value, or `harper-cli lint --ignore
<RuleName> <file>` to verify a rule name is recognised — it warns
`Cannot disable unknown rule` if not. The `markdown.IgnoreLinkTitle`
sub-key is also PascalCase; see `harper-ls/src/config.rs` for the full
schema.

The project's per-workspace dictionary lives at the repo root as
`.harper-dictionary.txt`. That path is harper-ls's built-in
`workspaceDictPath` default (resolved against the LSP workspace root),
so no explicit path is set in `.harper-ls.json` — harper-ls finds it
automatically.

The LTeX rule files use the standard ltex-ls layout. Add a project word
to `dictionary.en-US.txt`, silence a noisy rule by ID in
`disabledRules.en-US.txt`, and pin a per-sentence false positive in
`hiddenFalsePositives.en-US.txt` as a JSON line:

```
{"rule":"<RULE_ID>","sentence":".*install script.*"}
```

The `sentence` field is a Java regex matched against the full sentence.
A plain `.*<phrase>.*` substring works without escaping headaches and is
the recommended form unless you actually need anchors or word
boundaries.

### Finding a rule ID

LanguageTool/LTeX has hundreds of rules and the ID isn't always obvious
from the message. The fastest way to discover one:

1. Open the offending markdown file in nvim with ltex-ls-plus attached.
2. Move the cursor onto the diagnostic and run `:lua vim.diagnostic.open_float()`
   (or whatever your "show diagnostic" mapping is). The rule ID appears
   in the diagnostic source/code field.
3. Easier still: trigger the "Hide false positive" code action — it
   writes the correct line into `hiddenFalsePositives.en-US.txt` for you.

Common pitfall: **`MORFOLOGIK_RULE_EN_US` is the spell-checker.** It
only fires on misspelled words, never on grammar/usage issues. If you
see it suggested as the rule ID for a phrase like "install script",
that's wrong — keep looking.

## Vale CLI versus vale-ls

Vale has both a CLI (`vale`) and an LSP server (`vale-ls`). They read
the same `.vale.ini` and produce the same diagnostics, but they fit
different moments:

- **CLI is the canonical entry point.** `vale docs/source/ --glob='*.md'`
  run from the repo root is what we run before committing, and what
  CI would run if we ever add prose checks to CI.
- **vale-ls is a convenience.** It surfaces the same diagnostics in
  the editor as you type, so you catch issues earlier.

Neither one is "more correct" than the other; they're the same checks
delivered through different channels.

## Semantic line breaks

The docs use [semantic line breaks][semlb] — one clause per line, line
breaks at meaningful boundaries. LTeX needs to be told to treat these
soft breaks as spaces, otherwise it sees the second line as the start
of a new sentence and reports spurious capitalization issues. The nvim
config in `process_notes/nvim/lsp/ltex_plus.lua` sets:

```lua
markdown = { nodes = { SoftBreak = "default" } }
```

If you observe LTeX still flagging line-continuation issues after this,
add the offending rule ID to `.ltex/disabledRules.en-US.txt`.

[semlb]: https://sembr.org/

## What's installed where

| Tool | In container | On host | Why |
|---|---|---|---|
| `vale` (CLI) | yes | optional | Pinned in `.devcontainer/Dockerfile` (`VALE_VERSION`); used by the editing process |
| `vale-ls` | not yet | optional | Convenience for editor diagnostics; install if you want them |
| `harper-ls` | yes | optional | Pinned in `.devcontainer/Dockerfile` (`HARPER_VERSION`); also has a CLI mode for batch checks |
| `ltex-ls-plus` | yes | optional | Pinned in `.devcontainer/Dockerfile` (`LTEX_LS_PLUS_VERSION`); the release tarball bundles its own JRE, so no separate Java install |

All three servers run in the container so that an editor or agent
working inside it can get the same diagnostics as a host-side setup.
The biggest contributor to image size is `ltex-ls-plus` (~200 MB,
mostly the bundled JRE) — worth knowing if image size becomes a
concern, but the convenience of in-container debugging outweighs it
for now.

## Editor integration

We use Neovim 0.12+ with the built-in LSP. VSCode is not currently
supported for prose linting because the Vale extension is broken at
the time of writing; revisit when upstream fixes land.

Reference Neovim configs live in `docs/process_notes/nvim/`:

```
process_notes/nvim/
  init_snippet.lua            -- vim.lsp.enable() and diagnostic setup
  lua/plugins/prose.lua       -- lazy.nvim spec (ltex_extra.nvim)
  lsp/
    vale_ls.lua
    harper_ls.lua
    ltex_plus.lua
```

These files are **reference**, not auto-installed. Copy them into your
host `~/.config/nvim/` and adjust to fit your existing setup. The
intent is that the per-server `lsp/*.lua` files stay thin and the
substance lives in the project config files listed above — so updating
a project rule benefits everyone, not just one editor.

## Adding a new project word

| Tool | Where | Format |
|---|---|---|
| Vale | `.vale/styles/config/vocabularies/Project/accept.txt` | one word per line |
| Harper | `/.harper-dictionary.txt` | one word per line |
| LTeX | `.ltex/ltex.dictionary.en-US.txt` | one word per line |

If a word is genuinely project-specific (e.g. `Pikchr`, `SAMD21`), add
it to all three to avoid duplicate alerts. If a word is likely already
known to one tool but not the others, add it just where it's missing.

## Adding a new false-positive exemption

When a tool flags something we don't want to change:

1. **Vale** — narrow it: tighten the rule's `exceptions:` list, or use
   a Vale comment marker (`<!-- vale Google.Quotes = NO -->`) for a
   one-off case in the source file.
2. **Harper** — disable the responsible linter in `/.harper-ls.json`,
   or add the word to `/.harper-dictionary.txt` if it's a vocabulary
   issue.
3. **LTeX-plus** — for a class of cases, add the rule ID to
   `.ltex/ltex.disabledRules.en-US.txt`. For a specific sentence, add
   a JSON line to `.ltex/hiddenFalsePositives.en-US.txt`.

Prefer narrow exemptions over disabling entire rules. The point of the
linters is to surface things worth thinking about; broad disables
defeat that.

<!-- spellchecker:ignore MORFOLOGIK_RULE_EN_US,  -->

