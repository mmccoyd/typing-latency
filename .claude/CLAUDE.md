# Agent conventions

Conventions for code comments, prose style, committing, and rebasing in
this repo.
Each section below is mechanical enough to apply on a first
draft without further judgment calls.

Avoid filler affirmations ("great question", "excellent work", etc.).
Direct feedback is more useful.

## Code comments

Annotate code generously with short orienting comments above meaningful blocks.
Roughly one line per ~5 lines of code, scaled to block boundaries
rather than a strict cadence.
The comment should say *why* the block exists or what it accomplishes,
not restate the syntax.
This applies to all languages, including shell, Lua, Python, and C++.

## File headers

Every Python and Rust source file carries a two-line SPDX pair,
right after the file's description and before any code.
The description comes first, and all of it, summary and detail alike.

In Python, the pair follows the module docstring,
or opens the file when there's no docstring:

```python
"""Module docstring."""

# SPDX-FileCopyrightText: <year> Michael McCoyd
# SPDX-License-Identifier: MIT
```

In Rust, it follows the whole `//!` block:

```rust
//! Module summary.
//!
//! Any detail lines.

// SPDX-FileCopyrightText: <year> Michael McCoyd
// SPDX-License-Identifier: MIT
```

C++ follows `tlt_firmware/CPP.md` instead,
since cpplint reads only the first 10 lines.

The year is **the year the file was first written**, not the current year.
Don't bump it on edits.
When adding a new file, use the current year.
This rule keeps headers stable across edits and avoids year-flip churn
each January.

## Document intros

Open every document with an orienting intro: a summary prose sentence,
one or two lines, that says what the document is and covers.
Continue on the next line, with no blank line between,
for any details a reader needs before the first heading.
Often the intro briefly covers the document's scope.
The intro to this file is the pattern to follow.

Don't open with a bolded `**Scope:**` or `**Status:**` tag.
They read as glaring, and the bolding doesn't aid comprehension.
Fold the scope into the summary sentence instead.

For a genuine work-in-progress doc,
append a plain status line as the last line of the intro paragraph,
`Status: rough draft.`, not bolded, no blank line before it.

## Prose style (Markdown files)

Documentation in this repo follows the **Google developer documentation
style guide**, enforced by Vale via `.vale.ini` at the repo root.
The rules apply to every `.md` file in the repo—top-level READMEs, CLAUDE.md,
and so on—not just `docs/source/`.

Mechanical rules to follow on first draft:

- **Headings use sentence case:** `## Before committing`, not
  `## Before Committing`. Proper nouns and acronyms stay capitalized.
- **Voice follows who acts.**
    -   What the tester or software does: third person, with the thing
        as the subject, or passive when the action matters more than
        the actor. "The graph utility stores its output" or "the output
        is stored in the run folder", not "we store the output".
        This is the main style.
    -   What the reader does: imperative for steps, "Open the serial
        port"; second person elsewhere, "You can use the tester by
        itself".
    -   The author's judgment: "we". "We think the result is
        display-bound." This is why `Google.We` is off.

    Avoid `I`, `me`, `my` in docs prose.
    (Commit messages and conversational replies are exempt;
    this rule is about `.md` files.)
- **Use contractions:** `it's`, `don't`, `isn't`, `we're`.
- **Prefer `for example` / `that is`** over `e.g.` / `i.e.`.
- **Logical punctuation with quotation marks:** a comma or period goes
  inside the quotes only when it's part of what's quoted.
  Write `offers "Reopen in Container".`, not `offers "Reopen in Container."`,
  and `"Cursor shape", or`, not `"Cursor shape," or`.
  A quoted full sentence keeps its own end mark inside:
  `the log ends with "Upload complete."`
  For an exact string a reader types or searches for,
  such as a command, message, key, or trailer, prefer backticks.
- **Oxford comma** in lists of three or more.
- **`CLI` is accepted project vocabulary.** Don't rewrite it to
  "command-line tool" even though Google.WordList suggests it.
- **Semantic line breaks.** Break lines at meaningful clause or
  phrase boundaries and keep each line roughly under 80 characters.
  A blank line starts a new paragraph;
  a plain newline inside a paragraph is just a readability break,
  not a paragraph boundary.
  This keeps git diffs small and focused when prose is edited later.
  Don't merge semantically broken lines into long wrapped paragraphs
  unless the user asks.
  See `docs/TOOLING_PROSE.md` for the LTeX configuration that makes
  this play nicely with grammar checking.
  The breaks don't need to be strictly semantic, especially in a short
  two line intro, where any clean wrap is fine.
- **List indents use four spaces.** Write bullets as `-   item`
  (hyphen, three spaces, content at column 4),
  and indent continuation lines and nested bullets to column 4 as well.
  This keeps single- and multi-level lists visually consistent
  and makes code blocks inside list items work without surprises.
  The top-level README.md is the reference.
  Apply this convention only when already editing a file for other reasons.
  Don't do standalone indent-normalization sweeps,
  as they create churn on files whose content isn't changing.
- **Em dashes sparingly.** Vale's `EmDash` rule is off, so em dashes
  aren't flagged, but don't scatter them through the prose.
  A comma or a new sentence usually reads better.
  Keep em dashes for where they earn their place:
  a sharp aside, an abrupt turn, or a parenthetical that itself
  contains commas, where more commas would be ambiguous.

On passive voice: `Google.Passive` is off in `.vale.ini`,
because passive voice is often the right choice,
when the actor is genuinely unimportant or when the object of the action
is the subject of the paragraph.
Use active voice by default, but don't mechanically rewrite passive where
it reads better.

Project terms and acronyms (HID, CDC, USB, CLI, DNS, and so on) are in
`.vale/styles/config/vocabularies/Project/accept.txt`.
It's a term list, not a spelling list:
`Google.Headings`, `WordList`, and `WordListCase` read it as an exception
list, while spelling belongs to harper's dictionary.
If Vale rewrites a term you consider project vocabulary,
add it there rather than reshaping the sentence in every doc.

`.vale.ini` turns off several Google rules, each with its reason in a
comment beside it; that file is the list.
Don't rewrite prose to satisfy a rule it turns off.

After editing any `.md` file, run Vale on the changed file from the
repo root:

```bash
vale path/to/changed.md
```

Fix any new errors or warnings the edit introduced.
Pre-existing alerts in the file are fair game but not required.
Harper and LTeX run only as editor LSPs; there's no CLI step for them.

## Committing

The `/commit` skill drafts the message, crafting the why based on context.
It commits all the staged files as one commit and manages all the
mechanical and style rules for the commit.
The operational workflow — read diff, draft, validate, present, commit —
lives in the `/commit` skill.
Invoke it explicitly or naturally ("commit those").

The choice of what to stage *together* is made before the `/commit` call.

-   **Staging is the scoping decision.** One commit equals one coherent
    change.
    If the user says "commit those" with mixed changes, propose a
    split before invoking `/commit`.
-   **Scope tag** comes from the staged area:
    -   Add `(scope)` when it adds context: `fix(board):`, `feat(host):`.
    -   Omit when redundant (`docs(docs):` adds nothing).
    -   AI orientation and guidance uses `ai`: `docs(ai)`.

Agent commit conventions are in the `tl-codev` co-development container,
so if you're an agent reading this, you should have already loaded them.

## Rebasing

Always use `--committer-date-is-author-date` when rebasing:

```bash
git rebase --committer-date-is-author-date <base>

git commit --fixup=<sha>
git rebase --autosquash --committer-date-is-author-date <base>
```

Reason: rebase updates committer date to "now" by default,
but author date is the meaningful one (when the work happened).
Many tools display committer date, so without this flag, rebased commits
appear newer than they are.
