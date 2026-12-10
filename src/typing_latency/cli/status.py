"""Console UI for the serial stream — single Live line per trial, panels for errors."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from __future__ import annotations

from typing import TYPE_CHECKING

from rich.console import Console
from rich.live import Live
from rich.panel import Panel
from rich.text import Text

if TYPE_CHECKING:
    from typing_latency import context

# Truncation caps for the start-line app and note fields.
# App is the typed-into application name; note is the freeform subtitle.
APP_CAP = 30
NOTE_CAP = 40

# Single-character ellipsis used when a label is truncated.
_ELLIPSIS = '…'


def _shorten(text: str, cap: int, empty_label: str) -> str:
    """Shorten ``text`` to at most ``cap`` chars; substitute when empty."""
    if not text:
        return empty_label
    if len(text) <= cap:
        return text
    # Truncate and replace the final char with an ellipsis so the cap holds.
    return text[: cap - 1] + _ELLIPSIS


def _ms(value: int | None) -> str:
    """Return a latency right-aligned to 3 chars, ``---`` for none."""
    # Dashes as the device's typed report shows a missing latency
    return '---' if value is None else f'{value:>3}'


class StatusUI:
    """Console output for one `tlt-graph` serial or file command session.

    Owns a stdout :class:`Console` for the interactive UI and an
    independent stderr :class:`Console` reserved for the :mod:`logging`
    handler.
    A single :class:`Live` line tracks the current trial; it
    is committed in place on ``trial_commit`` and re-created
    for the next trial one line down.

    Errors stop any active Live before the Error prints
    so the framed message doesn't fight the in-place region.
    """

    def __init__(self) -> None:
        """Create the stdout console. No in-place region is active yet."""
        # highlight=False disables rich's auto-coloring of numbers,
        # paths, and other tokens — the trial line is meant to be
        # plain text with deliberate `[dim]` muting of secondary info.
        self._console = Console(highlight=False)
        # Only one of _live or _waiting is active at a time. _waiting is a
        # spinner shown before each trial; _live is the in-progress
        # trial line. _stop_active() handles whichever is current.
        self._live: Live | None = None
        self._waiting: Live | None = None
        # Per-trial state, reset on trial_begin.
        self._trial_num = 0
        self._baseline_done = False
        self._ab_count = 0
        self._last_ms: int | None = None

    def session_start(self, port: str, user: context.User | None) -> None:
        """Print the multi-line session header.

        ``port`` is the descriptor (serial path or log file); ``user``
        supplies app + note labels shown on line two. Both fields fall
        back to placeholders when empty so it's clear the session is
        intentionally unlabeled.
        """
        # Line 1: Tester utility name, plus the attached input.
        # Ports can be very long (/dev/serial/by-id/... on Linux),
        # so only title and port here.
        self._console.print()
        self._console.print(
            f'Graph Utility for Typing Latency Tester [dim]· {port}[/]'
        )
        # Line 2: User App | Note. Each truncated if it exceeds its cap.
        app = _shorten(user['app_name'] if user else '', APP_CAP, '(no app)')
        note = _shorten(user['note'] if user else '', NOTE_CAP, '(no note)')
        self._console.print(f'{app}  |  {note}')
        # Line 3: Legend for the test summary lines
        self._console.print(
            '[dim]Reporting minimum | median | maximum latency, in ms.[/]'
        )
        # Line 4: What user should do next, how to exit
        self._console.print(
            'Move focus to where the latency tester should type.'
        )
        self._console.print('[dim]Ctrl-C here to exit the graph utility.[/]')
        self._console.print()  # Visual white space gap
        # First-test spinner sits in the live slot until trial_begin.
        self._start_waiting('waiting for first test…')

    def trial_begin(self) -> None:
        """Start a new trial: bump counters, open a fresh Live line."""
        # Bump the visible trial number and reset within-trial state.
        self._trial_num += 1
        self._baseline_done = False
        self._ab_count = 0
        self._last_ms = None
        # Drop the waiting spinner (or any stale Live) before we take
        # the in-place slot for the trial line.
        self._stop_active()
        # New Live shows just "trial NN" until baseline / abs add detail.
        self._live = Live(
            self._render_trial(),
            console=self._console,
            refresh_per_second=4,
            transient=False,
        )
        self._live.start()

    def trial_baseline_done(self) -> None:
        """Mark baseline-measurement phase complete (``start`` doc arrived)."""
        self._baseline_done = True
        self._refresh()

    def trial_ab(self, last_ms: int | None) -> None:
        """Record one AB measurement, None for no latency; update the line."""
        self._ab_count += 1
        self._last_ms = last_ms
        self._refresh()

    def trial_commit(
        self,
        min_ms: int | None,
        median_ms: int | None,
        max_ms: int | None,
        stem: str,
    ) -> None:
        """Lock the current trial line in place with final stats.

        The stats are None when no AB measured a latency.
        """
        # Final form replaces the live form on the same line slot.
        # Latency fields are right-aligned to 3 chars so column 1 doesn't
        # shift when values cross digit boundaries.
        # Supporting fields (test number, AB count, file stem) render
        # dim so the latency triple — the actual measurement — stands
        # out as the line's headline.
        line = Text.from_markup(
            f'[dim]test {self._trial_num:>2}[/]'
            f' · [dim]{self._ab_count:>2} ABs[/]'
            f' · {_ms(min_ms)} | {_ms(median_ms)} | {_ms(max_ms)} ms'
            f' · [dim]{stem}[/]'
        )
        if self._live is not None:
            self._live.update(line)
            self._stop_active()
        else:
            # Non-serial path (file mode) — no Live was started.
            self._console.print(line)
        # Hand the in-place slot back to a spinner until the next trial.
        self._start_waiting('waiting for next test…')

    def session_end(self) -> None:
        """Tear down any active in-place region. Idempotent."""
        self._stop_active()

    def exiting(self) -> None:
        """Print a dim ``Exiting`` line after a Ctrl-C interrupt."""
        # Stop any in-place region so the message lands on its own line,
        # not on top of a half-rendered trial or waiting region. The
        # blank line above gives visual separation from the prior
        # output, matching the previous plain-print behavior.
        self._stop_active()
        self._console.print()
        self._console.print('[dim]Exiting[/]')

    def protocol_error(
        self, doc_type: str, errors: list[str], log_hint: str | None
    ) -> None:
        """Frame a protocol-validation failure in a red panel."""
        self._stop_active()
        # Bullet each validator error; append log hint when relevant.
        body = '\n'.join(f'• {e}' for e in errors)
        if log_hint:
            body += f'\n\n{log_hint}'
        self._console.print(
            Panel.fit(
                body,
                title=f'[bold red]protocol error in `{doc_type}`[/bold red]',
                border_style='red',
            )
        )

    def not_json(self, exc: Exception, hint: str | None) -> None:
        """Report input that doesn't parse as JSON in a red panel."""
        self._stop_active()
        # The parser's own message names what it tripped on
        body = f'{type(exc).__name__}: {exc}'
        if hint:
            body += f'\n\n{hint}'
        self._console.print(
            Panel.fit(
                body,
                title='[bold red]input is not valid JSON[/bold red]',
                border_style='red',
            )
        )

    def serial_lost(self, exc: Exception, log_hint: str | None) -> None:
        """Report a mid-stream serial drop in a red panel."""
        self._stop_active()
        body = f'{type(exc).__name__}: {exc}'
        if log_hint:
            body += f'\n\n{log_hint}'
        self._console.print(
            Panel.fit(
                body,
                title='[bold red]serial port lost[/bold red]',
                border_style='red',
            )
        )

    def serial_open_failed(self, port: str, exc: Exception) -> None:
        """Report inability to open the serial port (pre-stream)."""
        self._stop_active()
        body = (
            f'{type(exc).__name__}: {exc}\n\n'
            f'Run `tlt-graph list` or see help for how to list the ports.'
        )
        self._console.print(
            Panel.fit(
                body,
                title=f'[bold red]cannot open serial port `{port}`[/bold red]',
                border_style='red',
            )
        )

    def _render_trial(self) -> Text:
        """Build the live trial line from current state."""
        # Build dot-separated segments only for state we actually have.
        # AB count holds ≥2 chars and latency ≥3, so the line doesn't
        # jitter as digits grow during a trial. The AB count replaces
        # the baseline marker once the first AB arrives — they share
        # the same slot, since one supersedes the other. Supporting
        # fields render dim; the live latency reading stays full-bright.
        parts = [f'[dim]test {self._trial_num:>2}[/]']
        if self._ab_count > 0:
            parts.append(f'[dim]{self._ab_count:>2} ABs[/]')
        elif self._baseline_done:
            parts.append('baseline')
        # Every AB sets the last latency, so a count means there is one
        if self._ab_count > 0:
            parts.append(f'last {_ms(self._last_ms)} ms')
        return Text.from_markup(' · '.join(parts))

    def _refresh(self) -> None:
        """Push the latest rendered line into the active Live."""
        if self._live is not None:
            self._live.update(self._render_trial())

    def _start_waiting(self, message: str) -> None:
        """Open a between-trials placeholder in the in-place slot.

        Static text — no animation — so the eye isn't drawn to it
        during the gaps between trials. Rendered dim because it's a
        placeholder, not data. ``transient=True`` so it disappears
        when the next trial's Live takes over, instead of leaving a
        stale waiting line in the scrollback.
        """
        self._stop_active()
        self._waiting = Live(
            Text.from_markup(f'[dim]{message}[/]'),
            console=self._console,
            refresh_per_second=1,
            transient=True,
        )
        self._waiting.start()

    def _stop_active(self) -> None:
        """Stop whichever in-place region is current. Safe to call always."""
        if self._live is not None:
            self._live.stop()
            self._live = None
        if self._waiting is not None:
            self._waiting.stop()
            self._waiting = None
