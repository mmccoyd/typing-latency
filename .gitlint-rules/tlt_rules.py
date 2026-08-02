"""Project-specific commit-message rules for typing-latency-tester.

Enforces the Why / What / Co-developed-by structure documented in
.claude/CLAUDE.md so the agent and humans don't need to re-read the
guide on every commit.
"""

import re

from gitlint.rules import CommitRule, RuleViolation


# The body must capture the motivation behind the change.
class BodyRequiresWhy(CommitRule):
    name = 'body-requires-why'
    id = 'UC1'

    def validate(self, commit):
        if not any(line.startswith('Why:') for line in commit.message.body):
            return [RuleViolation(self.id, "Body must contain a 'Why:' line")]


# The Why: block uses a 1-2 line summary followed (optionally) by detail lines,
# with no blank line between summary and details. Heuristic: the summary must
# end with a period within the first two lines of the block; any detail line
# after the summary must start with a capital letter (no paragraph break).
class BodyWhyStructure(CommitRule):
    name = 'body-why-structure'
    id = 'UC2'

    def validate(self, commit):
        body = commit.message.body

        # Find the Why: line; UC1 covers the missing-Why case.
        why_idx = next(
            (i for i, line in enumerate(body) if line.startswith('Why:')),
            None,
        )
        if why_idx is None:
            return

        # The Why: block runs until a blank line or the next known field.
        block = []
        for line in body[why_idx:]:
            if line == '' or line.startswith(('What:', 'Co-developed-by:')):
                break
            block.append(line)

        # Strip the 'Why:' prefix so line 0 is just the summary content.
        content = [block[0][len('Why:') :].lstrip()] + block[1:]

        # Single-line Why: block — nothing structural to check.
        if len(content) == 1:
            return

        # The summary must close with a period on line 0 or line 1 of the block.
        summary_end = next(
            (
                i
                for i in range(min(2, len(content)))
                if content[i].rstrip().endswith('.')
            ),
            None,
        )
        if summary_end is None:
            return [
                RuleViolation(
                    self.id,
                    'Why: summary should end with a period within the first '
                    'two lines of the Why: block',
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


# When a Co-developed-by trailer exists, it must be a real literal value,
# not a shell substitution that slipped through `git commit -m`.
class CoDevelopedByTrailer(CommitRule):
    name = 'co-developed-by-literal'
    id = 'UC3'

    # Format: 'Co-developed-by: Claude <Model> <version> via Claude Code <version>'
    _trailer_re = re.compile(
        r'^Co-developed-by: Claude (Opus|Sonnet|Haiku) [0-9.]+ '
        r'via Claude Code [0-9.]+$'
    )

    def validate(self, commit):
        # Skip silently if no trailer present — solo human commits are allowed.
        trailers = [
            l for l in commit.message.body if l.startswith('Co-developed-by:')
        ]
        if not trailers:
            return

        violations = []
        for line in trailers:
            # Catch the specific failure mode the CLAUDE.md warns against.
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
