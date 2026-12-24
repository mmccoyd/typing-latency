"""Commit-message rules for the typing-latency-tester repository.

Enforces the Why / Co-developed-by structure documented in
`dev_docs/ai_setup/commit_message_rules.md`,
so the agent and humans don't need to re-read the guide on every commit.

Ported whole from the co-development container repo's copy rather than
trimmed: the structure these three rules check is the shared commit
convention, not a product-specific one, and a stripped copy is the kind
that drifts. Edit it there and port here rather than the reverse; the
`gitlint` health check compares the copies while the repos are still
mounted side by side.

Don't change the file name to a bare `rules.py`.
gitlint imports an extra-path module by bare name,
and its own contrib package is `gitlint/contrib/rules/`, so a copy named
`rules.py` loses to that one and silently supplies no rules at all.
"""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

import re

# gitlint imports. Suppress warnings about unknown types, as
# their types are defined in gitlint's own environment, not more broadly.
# Each checker needs its own directive and ignores the other's, and both
# must sit on the import line: neither reads one on the line above.
# mypy's comes first, as it only reads a leading comment.
from gitlint.git import (  # type: ignore[import-not-found]  # ty: ignore[unresolved-import]
    GitCommit,
)
from gitlint.rules import (  # type: ignore[import-not-found]  # ty: ignore[unresolved-import]
    CommitRule,
    RuleViolation,
)

# Suppress warning about missing __init__.py, as this directory can't use it.
# This file is loaded by path through gitlint's `extra-path`, never
# imported as a package, so the fix INP001 asks for can't apply.
# Suppressed in the file rather than in a config, since the module is
# carried across three repos that each configure ruff separately.
# ruff: noqa: INP001


def _sentence_end(line: str, *, in_code: bool) -> tuple[int | None, bool]:
    """Return the first sentence-ending period, and the trailing code state.

    A period ends a sentence when it sits outside a `` span and either
    closes the line or is followed by a space and a capital. That second
    test is what tells `vs.` and the dots in `0.16.1` apart from a real
    sentence end. The code state is carried in and back out so a span
    opened on one line and closed on the next doesn't mask what follows.

    `BodyWhyStructure.validate` carries the worked examples, since the
    rule they describe is about a whole block rather than one line.
    """
    found = None
    for i, char in enumerate(line):
        if char == '`':
            in_code = not in_code
            continue
        if char != '.' or in_code or found is not None:
            continue
        next_char = line[i + 1] if i + 1 < len(line) else ''
        after = line[i + 2] if i + 2 < len(line) else ''
        if next_char == '' or (next_char == ' ' and after.isupper()):
            found = i
    return found, in_code


class BodyRequiresWhy(CommitRule):  # type: ignore[misc]
    """Require a `Why:` line, so the body carries the motivation."""

    name = 'body-requires-why'
    id = 'UC1'

    def validate(self, commit: GitCommit) -> list[RuleViolation] | None:
        """Return a violation when the body has no `Why:` line."""
        if not any(line.startswith('Why:') for line in commit.message.body):
            return [RuleViolation(self.id, "Body must contain a 'Why:' line")]
        return None


class BodyWhyStructure(CommitRule):  # type: ignore[misc]
    """Check the shape of the `Why:` block.

    The block starts with a `Why: ...` summary sentence over one or two lines.
    That summary sentence ends with a period and a new line.
    Heuristic: the first period outside ``, counted as a sentence end when
    it closes the line or is followed by a space and a capital.
    It is optionally followed by detail lines, with no blank line between
    the summary and the start of the detail lines.
    The first detail line starts with a capital.
    """

    name = 'body-why-structure'
    id = 'UC2'

    def validate(self, commit: GitCommit) -> list[RuleViolation] | None:
        """Return a violation when the `Why:` block breaks that shape.

        The examples name a verdict rather than compare violation objects,
        so each line reads as the rule it stands for. The first argument
        is the `Why:` line without its prefix, the rest are the lines
        under it. gitlint holds the subject as the title, so a real body
        opens with the blank line under it and the fixture does too.

        Args: `commit` is the body lines past the header line.

        Some helper methods for our examples:

        >>> from types import SimpleNamespace as NS
        >>> def check(*lines):
        ...     body = ['', 'Why: ' + lines[0], *lines[1:], '']
        ...     return BodyWhyStructure().validate(NS(message=NS(body=body)))
        >>> def good(*lines):
        ...     assert check(*lines) is None, lines
        >>> def bad(*lines):
        ...     assert check(*lines) is not None, lines

        Good:

        >>> good('Good foo.', 'Detail')         # Sentence, then detail
        >>> good('Good bar', 'as well.', 'Detail...')  # Over two lines
        >>> good('Good and no detail.')         # Summary on its own
        >>> good('Good change; simple detail really.')  # Still one sentence

        Bad:

        >>> bad('Bad. Bad.')                    # Sentence ends mid line
        >>> bad('Bad')                          # No sentence end at all
        >>> bad('Two problems in `src/util/`:')  # Colon isn't a sentence end
        >>> bad('Good foo.', 'detail lowercase')  # Detail not capitalized

        A `` span opened on one line and closed on the next still ends the
        sentence, because the scan carries the state between them:

        >>> good('follow rename in `chore(proto): fields',
        ...      'event_from_ref`.', 'Detail')
        """
        body = commit.message.body

        # Find the Why: line; UC1 covers the missing-Why case.
        why_idx = next(
            (i for i, line in enumerate(body) if line.startswith('Why:')),
            None,
        )
        if why_idx is None:
            return None

        # The Why: block runs until a blank line or the next known field.
        block = []
        for line in body[why_idx:]:
            if line == '' or line.startswith(('What:', 'Co-developed-by:')):
                break
            block.append(line)

        # Strip the 'Why:' prefix so line 0 is just the summary content.
        content = [block[0][len('Why:') :].lstrip(), *block[1:]]

        # The summary is one sentence closing at the end of line 0 or 1.
        # Walking both in turn carries the code-span state between them.
        in_code = False
        summary_end = None
        for i in range(min(2, len(content))):
            line = content[i].rstrip()
            idx, in_code = _sentence_end(line, in_code=in_code)
            if idx is None:
                continue
            if idx != len(line) - 1:
                return [
                    RuleViolation(
                        self.id,
                        'Why: summary must be one sentence ending at a line '
                        'break, not part-way through a line',
                    )
                ]
            summary_end = i
            break

        # Nothing closed in two lines: either the gist isn't stated up
        # front, or the summary trails off into a colon and a list.
        if summary_end is None:
            return [
                RuleViolation(
                    self.id,
                    'Why: summary must state the gist as one sentence '
                    'closing with a period within the first two lines',
                )
            ]

        # If details follow the summary, they must start with a capital
        # on the very next line (no blank line as paragraph break).
        next_idx = summary_end + 1
        if next_idx < len(content):
            first_char = content[next_idx].lstrip()[:1]
            if first_char and not first_char.isupper():
                return [
                    RuleViolation(
                        self.id,
                        'Why: detail lines should start with a capital letter '
                        '(summary and details share one paragraph — no blank line)',
                    )
                ]
        return None


class CoDevelopedByTrailer(CommitRule):  # type: ignore[misc]
    """Require any `Co-developed-by` trailer to be a literal value.

    A trailer written through `git commit -m` can carry an unexpanded
    `$(...)` substitution, which this catches rather than recording.
    """

    name = 'co-developed-by-literal'
    id = 'UC3'

    # Trailer is:
    # Co-developed-by: Claude <Model> <version> via Claude Code <version>
    _trailer_re = re.compile(
        r'^Co-developed-by: Claude (Fable|Opus|Sonnet|Haiku) [0-9.]+ '
        r'via Claude Code [0-9.]+$'
    )

    def validate(self, commit: GitCommit) -> list[RuleViolation] | None:
        """Return violations for malformed `Co-developed-by` trailers."""
        # Skip silently if no trailer present — solo human commits are allowed.
        trailers = [
            line
            for line in commit.message.body
            if line.startswith('Co-developed-by:')
        ]
        if not trailers:
            return None

        violations = []
        for line in trailers:
            # Catch an unexpanded `$(claude --version)`,
            # as shell substitution doesn't run inside `git commit -m`.
            if '$(' in line:
                violations.append(
                    RuleViolation(
                        self.id,
                        'Co-developed-by contains literal $(...) — '
                        'run the substitution separately and paste the value',
                        line,
                    )
                )
            elif not self._trailer_re.match(line):
                violations.append(
                    RuleViolation(
                        self.id,
                        'Co-developed-by must match: '
                        "'Co-developed-by: Claude <Model> <version> via Claude Code <version>'",
                        line,
                    )
                )
        return violations
