# Tooling for prose

This project uses three complementary linters to keep the documentation
prose consistent and readable: **Harper**, **Vale**, and **LTeX-plus**.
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
| Harper | Lightweight grammar and usage: pronoun agreement, repeated words, hedging, inflection | Built-in linter set, English-specific |
| Vale | Style-guide rules (Google dev docs guide): sentence-case headings, contractions, voice, terminology | YAML rules under `.vale/styles/` |
| LTeX-plus | Deeper grammar via LanguageTool: tense, agreement, register, picky stylistic rules | LanguageTool rule database |

Overlap is small. When two tools flag the same issue, that's a strong
signal it's worth fixing. When only one flags it, it's still usually
worth a look.

## Where each one is configured

| Tool | Project files | Notes |
|---|---|---|
| Harper | `.config/harper-ls/harper-ls.json`, `.config/harper-ls/dictionary.txt` | Editor LSP integrations read these on attach |
| Vale | `.vale.ini`, `.vale/styles/Google/` | `vale sync` restores the `gitignored` Google styles |
| LTeX-plus | `.ltex/ltex.dictionary.en-US.txt`, `.ltex/ltex.disabledRules.en-US.txt`, `.ltex/ltex.hiddenFalsePositives.en-US.txt` | Loaded by `ltex_extra.nvim` (or any LTeX integration that respects the convention) |

The `ltex-ls-plus` release tarball bundles its own JRE, so a host
install needs no separate Java.

The Harper config disables the `UseTitleCase` linter, because Vale's
Google style enforces sentence-case headings — having both flag the same
text in opposite directions would be noise. The `harper-ls` JSON shape is:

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
rule-name form in Harper `v2.0` `harper-core`, and `harper-ls` silently
drops unknown keys, so a snake-case `use_title_case` entry is ignored,
and the linter runs with its default (`true`).

These settings take effect only when the editor sends them wrapped in a
`harper-ls` section key. Sent bare they're ignored in full, with no error
and no log line, a second silent failure beside the PascalCase one.

There's a separate `harper-cli`, not installed here, and not much use if
it were: `harper-cli lint` takes no config option, so it can't tell you
whether this repo's Harper config is in effect. What it would add is
rule-name discovery, listing every rule with its default value.

The `markdown.IgnoreLinkTitle` subkey is also PascalCase; see
`harper-ls/src/config.rs` for the full schema.

The project's per-workspace dictionary lives at
`.config/harper-ls/dictionary.txt`. That isn't the `harper-ls` built-in
default, so `.config/harper-ls/harper-ls.json` sets `workspaceDictPath`
to it explicitly, alongside `fileDictPath` and `ignoredLintsPath`.

The LTeX rule files use the prefixed `ltex-ls` layout. Add a project word
to `ltex.dictionary.en-US.txt`, silence a noisy rule by ID in
`ltex.disabledRules.en-US.txt`, and pin a per-sentence false positive in
`ltex.hiddenFalsePositives.en-US.txt` as a JSON line:

```
{"rule":"<RULE_ID>","sentence":".*install script.*"}
```

The `sentence` field is a Java regex matched against the full sentence.
A plain `.*<phrase>.*` substring works without escaping headaches and is
the recommended form unless you actually need anchors or word
boundaries.

`.ltex/` also holds an unprefixed `disabledRules.en-US.txt` and
`hiddenFalsePositives.en-US.txt`, untouched since May 2026 and read by
nothing found so far. The prefixed set is the live one; treat the
unprefixed pair as abandoned until someone confirms it either way.

### Finding a rule ID

LanguageTool/LTeX has hundreds of rules and the ID isn't always obvious
from the message. The fastest way to discover one:

1. Open the offending Markdown file in Neovim with `ltex-ls-plus` attached.
2. Move the cursor onto the diagnostic and run `:lua vim.diagnostic.open_float()`
   (or whatever your "show diagnostic" mapping is). The rule ID appears
   in the diagnostic source/code field.
3. Easier still: trigger the "Hide false positive" code action — it
   writes the correct line into `ltex.hiddenFalsePositives.en-US.txt`
   for you.

Common pitfall: **`MORFOLOGIK_RULE_EN_US` is the spell-checker.** It
only fires on misspelled words, never on grammar/usage issues. If you
see it suggested as the rule ID for a phrase like "install script,"
that's wrong — keep looking.

## Vale CLI versus vale-ls

Vale has both a CLI (`vale`) and an LSP server (`vale-ls`). They read
the same `.vale.ini` and produce the same diagnostics, but they fit
different uses:

- **CLI is the canonical entry point.** `vale docs/source/ --glob='*.md'`
  run from the repo root is what we run before committing, and what
  CI would run if we add prose checks to CI.
- **`vale-ls` is a convenience.** It surfaces the same diagnostics in
  the editor as you type, so you catch issues earlier.

Two things to know before wiring the CLI into a gate. It exits non-zero
for errors only, so a file carrying nothing but warnings exits 0, and a
check reading exit status alone would pass nearly everything. It also
resolves `.vale.ini` by walking up from the working directory, never
from the file being linted, so an invocation from outside the repo finds
no configuration and exits 2.

Neither one is better than the other; they're the same checks
run through different channels.

## Semantic line breaks

The docs use [semantic line breaks][semlb] — one clause per line, line
breaks at meaningful boundaries. LTeX needs to be told to treat these
soft breaks as spaces, otherwise it sees the second line as the start
of a new sentence and reports spurious capitalization issues. The Neovim
config in `process_notes/nvim/lsp/ltex_plus.lua` sets:

```lua
markdown = { nodes = { SoftBreak = "default" } }
```

If you observe LTeX still flagging line-continuation issues after this,
add the offending rule ID to `.ltex/ltex.disabledRules.en-US.txt`.

[semlb]: https://sembr.org/

## What's installed where

| Tool | In container | On host | Why |
|---|---|---|---|
| `harper-ls` | yes | optional | Pinned in `docker/Dockerfile` (`HARPER_VERSION`); also has a CLI mode for batch checks |
| `vale` (CLI) | yes | optional | Pinned in `docker/Dockerfile` (`VALE_VERSION`); used by the editing process |
| `vale-ls` | not yet | optional | Convenience for editor diagnostics; install if you want them |
| `ltex-ls-plus` | yes | optional | Pinned in `docker/Dockerfile` (`LTEX_LS_PLUS_VERSION`); the release tarball bundles its own JRE, so no separate Java install |

All three servers run in the container so that an editor or agent
working inside it can get the same diagnostics as a host-side setup.
The biggest contributor to image size is `ltex-ls-plus` (~200 MB,
mostly the bundled JRE) — worth knowing if image size becomes a
concern, but the convenience of in-container debugging outweighs it
for now.

## Editor integration

We use Neovim 0.12+ with the built-in LSP. VSCode isn't currently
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
intent is that the per-server `lsp/*.lua` files stay thin, and the
substance lives in the project config files listed above — so updating
a project rule benefits everyone, not just one editor.

## Adding a new project word

| Tool | Where | Format |
|---|---|---|
| Vale | `.vale/styles/config/vocabularies/Project/accept.txt` | one word per line |
| Harper | `.config/harper-ls/dictionary.txt` | one word per line |
| LTeX | `.ltex/ltex.dictionary.en-US.txt` | one word per line |

If a word is genuinely project-specific (e.g., `Pikchr`, `SAMD21`), add
it to all three to avoid duplicate alerts. If a word is likely already
known to one tool but not the others, add it just where it's missing.

## Adding a new false-positive exemption

When a tool flags something we don't want to change:

1. **Harper** — turn off the responsible linter in
   `.config/harper-ls/harper-ls.json`, or add the word to
   `.config/harper-ls/dictionary.txt` if it's a vocabulary issue.
2. **Vale** — narrow it: tighten the rule's `exceptions:` list, or use
   a Vale comment marker (`<!-- vale Google.Quotes = NO -->`) for a
   one-off case in the source file.
3. **LTeX-plus** — for a class of cases, add the rule ID to
   `.ltex/ltex.disabledRules.en-US.txt`. For a specific sentence, add
   a JSON line to `.ltex/ltex.hiddenFalsePositives.en-US.txt`.

Prefer narrow exemptions over disabling entire rules. The point of the
linters is to surface things worth thinking about; broad disables
defeat that.

<!-- spellchecker:ignore MORFOLOGIK_RULE_EN_US,  -->

