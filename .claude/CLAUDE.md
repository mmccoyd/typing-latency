# Agent conventions

Avoid filler affirmations ("great question", "excellent work", etc.) — direct feedback is more useful.

## Code comments

Annotate code generously with short orienting comments above meaningful blocks
— roughly one line per ~5 lines of code, scaled to block boundaries rather than
a strict cadence. The comment should say *why* the block exists or what it
accomplishes, not restate the syntax. This applies to all languages, including
shell, Lua, Python, and C++.

## File headers

Source files under `src/` carry a two-line SPDX header
immediately after the module docstring:

```python
"""Module docstring."""

# SPDX-FileCopyrightText: <year> Michael McCoyd
# SPDX-License-Identifier: MIT
```

The year is **the year the file was first written**, not the
current year. Don't bump it on edits. When adding a new file,
use the current year. This rule keeps headers stable across
edits and avoids year-flip churn each January.

## Prose style (Markdown files)

Documentation in this repo follows the **Google developer documentation
style guide**, enforced by Vale via `.vale.ini` at the repo root. The
rules apply to every `.md` file in the repo—top-level READMEs, AGENTS.md,
devcontainer docs, and so on—not just `docs/source/`.

Mechanical rules to follow on first draft:

- **Em dashes have no spaces:** `word—word`, not `word — word`.
- **Headings use sentence case:** `## Before committing`, not
  `## Before Committing`. Proper nouns and acronyms stay capitalized.
- **Second person or imperative, not first-person plural.** Write
  "you can run" or "run the script," not "we run" or "our script."
  Avoid `I`, `me`, `my` in docs prose. (Commit messages and
  conversational replies are exempt; this rule is about `.md` files.)
- **Use contractions:** `it's`, `don't`, `isn't`, `we're`.
- **Prefer `for example` / `that is`** over `e.g.` / `i.e.`.
- **Avoid `will`—use present tense.** "The script runs on boot," not
  "The script will run on boot."
- **Punctuation inside quotation marks:** `"done."` not `"done".`
- **Oxford comma** in lists of three or more.
- **`CLI` is accepted project vocabulary.** Don't rewrite it to
  "command-line tool" even though Google.WordList suggests it.
- **Semantic line breaks.** Break lines at meaningful clause or
  phrase boundaries and keep each line roughly under 80 characters.
  A blank line starts a new paragraph; a plain newline inside a
  paragraph is just a readability break, not a paragraph boundary.
  This keeps git diffs small and focused when prose is edited later.
  Don't merge semantically broken lines into long wrapped paragraphs
  unless the user asks. See `docs/PROSE_TOOLING.md` for the LTeX
  configuration that makes this play nicely with grammar checking.
- **List indents use four spaces.** Write bullets as `-   item`
  (hyphen, three spaces, content at column 4), and indent continuation
  lines and nested bullets to column 4 as well. This keeps single-
  and multi-level lists visually consistent and makes code blocks
  inside list items work without surprises. The top-level README.md
  is the reference. Apply this convention only when already editing
  a file for other reasons—don't do standalone indent-normalization
  sweeps, as they create churn on files whose content isn't changing.

On passive voice: Vale's `Google.Passive` fires on every passive
construction, but passive voice is often the right choice—when the
actor is genuinely unimportant, or when the object of the action is
the subject of the paragraph. Use active voice by default, but don't
mechanically rewrite passive where it reads better. A triggered
`Google.Passive` suggestion is not automatically a bug.

Project acronyms (HID, CDC, USB, CLI, DNS, and so on) are in
`.vale/styles/config/vocabularies/Project/accept.txt`. If Vale flags
a new acronym you consider project vocabulary, add it there rather
than expanding it in every doc.

After editing any `.md` file, run Vale on the changed file from the
repo root:

```bash
vale path/to/changed.md
```

Fix any new errors or warnings the edit introduced. Pre-existing
alerts in the file are fair game but not required. Harper and LTeX
run only as editor LSPs; there's no CLI step for them.

## Before committing

Always review the staged diff before writing the commit message:

1. Run `git diff --cached` and read every changed file
2. Verify the message accurately covers all changes — nothing omitted, nothing overstated
3. Check the Why and What lines reflect the actual motivation, not just mechanics
4. Confirm the `Co-developed-by` trailer uses a literal version string (run `claude --version` first, then paste the value — do not embed `$(...)` substitutions)
5. Show the user the proposed message and get approval before running `git commit`

## Commit conventions

Commits in this repo should use this structure:

```
<short subject — what changed, one line>

Why: <summary of the motivation — prefer one line, allow two>
<details starting on the next line, no blank line between>

What: <brief description of the concrete change made>

Co-developed-by: Claude <model> <cli-version>
```

- Subject line: max 50 characters, **conventional commits** prefix required:
  `fix:` `feat:` `chore:` `docs:` `refactor:` `style:` `test:` `perf:`
  Add a **scope** in parentheses when it adds useful context: `fix(board): ...`
  Omit scope when it would be redundant (e.g. `docs(docs):` adds nothing).
  The devcontainer scope is `dev`: `chore(dev):` or `docs(dev):` — almost never anything else.
  Example: `fix: handle None from psutil.cpu_count()`
  Example with scope: `chore(dev): preseed PlatformIO cache in Dockerfile`
- **Why** is the most important part — capture the motivation, not just the mechanics
- **Why opens with a one- or two-line summary.** Pick the best summary of the *why* that fits on one line; extend to two only if it genuinely needs it. Details follow on the next line with a plain line break, not a blank-line paragraph break
- **What** is a brief factual summary of what was modified
- Include the `Co-developed-by` trailer whenever Claude co-developed the commit
- The trailer captures both the Claude model and the Claude Code version in one line:
  `Co-developed-by: Claude Sonnet 4.6 via Claude Code 2.1.74`
  Run `claude --version` to get the version; use the human model name (e.g. Sonnet 4.6, Opus 4.6).
  No angle brackets needed — we're not putting an email there, so the `<email>` convention doesn't apply.
- **Do not embed shell substitutions** like `$(...)` in the trailer — they are not evaluated inside `git commit -m` and will appear as literal text in the commit log. Run the command separately, capture the value, then interpolate it into the message.

## Rebasing

Always use `--committer-date-is-author-date` when rebasing:

```bash
git rebase --committer-date-is-author-date -i <base>
```

Reason: rebase updates committer date to "now" by default, but author date is the
meaningful one (when the work happened). Many tools display committer date, so without
this flag, rebased commits appear newer than they are.
