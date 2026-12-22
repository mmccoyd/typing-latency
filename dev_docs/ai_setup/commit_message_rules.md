# Commit message rules: Rationale

We use gitlint to validate commit messages.
This doc captures the rationale behind the project-specific rules,
the ones beyond stock conventional-commits and subject-length.
If a rule trips and the fix isn't obvious, this is the place to look.

The `commit-msg` git hook runs the checks if gitlint is present.
The rules live in `.gitlint` and `.gitlint-rules/commit_rules.py` at the
repo root.
That module is carried whole in each repo that wires the chain, so edit it
in the co-development container repo and port from there.

## `UC2`: The `Why` summary rule

**The rule.** In the `Why:` block, the summary is one sentence that
closes at the end of the first or second line. Any detail lines that
follow start with a capital letter on the immediately next line — no
blank line between summary and details.

A period part-way through a line fails, so `Bad. Bad.` doesn't pass as a
summary, and neither does a line trailing off into a colon and a list.
The module's docstring carries the worked examples as doctests.

### Why a *line* count, not a sentence count

-   **Easier visual scan as a title.** A short top line reads at a glance.
    The `Why:` line acts like a subtitle for the commit body —
    the reader picks up the motivation in one pass without parsing
    the full block.
-   **Deterministic scan budget.** Lines have a fixed maximum width,
    so "ends at line 1" or "ends at line 2" is a concrete distance.
    "Ends at the first sentence" forces the reader to scan an
    unknown distance before knowing they've seen the summary.
-   **Two-line allowance.** Sometimes a line's worth of characters
    can't carry the motivation. A second line is permitted.

### How the gitlint rule reads the block

-   A wrap from line 1 into line 2 reads as a natural continuation,
    not a new section. The wrapped portion is still part of the
    summary.
-   The signal that the summary has ended is a new sentence starting
    on a fresh line — capitalized, following a period.
-   A period counts as a sentence end only outside a backtick span, and only
    when it closes the line or is followed by a space and a capital.
    That's what tells `vs.` and the dots in `0.16.1` apart from a real
    ending, and the backtick state carries from line 1 into line 2 so a
    span split across the wrap doesn't mask the period.
-   The rule fires when no sentence closes a line within the first two,
    when a sentence ends part-way through a line, or when content after
    the summary doesn't start with a capital on the very next line.

## `UC1`: The body must contain a `Why:` line

Captures motivation. No nuance — required for every commit.

## `UC3`: `Co-developed-by` trailer must be a literal version string

Catches the failure mode where `$(claude --version)` leaks into a
commit because shell substitution doesn't run inside `git commit -m`.
The trailer itself is optional (solo human commits don't need it);
the rule only fires when a trailer is present.
