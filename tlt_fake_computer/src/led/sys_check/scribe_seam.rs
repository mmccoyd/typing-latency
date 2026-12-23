//! Check 5, the seam with `core`'s `Scribe`: a fresh `Scribe` sees the two
//! synthetic presses as the check planned them.
//! No hardware in it; a mismatch halts the board.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use tlt_fake_core::led::scribe::{Fate, Line, Scribe};
use tlt_fake_core::{Key, Keypress};

/// Check 5: `core`'s `Scribe` sees the two presses as the check planned them.
///
/// Their ticks differ, so each `observe` holds its press, and the two
/// `tick_passed` calls settle them in order.
///
/// # Panics
///
/// On a mismatch, with an `error` line naming the call, so the bracket never
/// closes.
#[expect(
    dead_code,
    reason = "run calls it once `Scribe`'s methods have bodies, phase 4"
)]
pub(super) fn check(first: Keypress, second: Keypress) {
    let mut scribe = Scribe::new();
    for press in [first, second] {
        let line = scribe.observe(press);
        defmt::assert!(
            line.is_none(),
            "event=sys_check_error call=observe returned={}",
            line_name(line)
        );
    }
    for press in [first, second] {
        // The press's own line, with its planned tick held; the check planned
        // both presses ahead, so a plan with no tick is itself a failure
        let expected = press.plan.tick().map(|tick| Line {
            fate: Fate::Press(tick),
            key: press.key,
            arrival: press.arrival,
            usb_frame: press.usb_frame,
        });
        let line = scribe.tick_passed();
        defmt::assert!(
            expected.is_some_and(|expected| line == Some(expected)),
            "event=sys_check_error call=tick_passed returned={}",
            line_name(line)
        );
    }
}

/// A `Scribe` return for the error line: the line's fate and key, or none.
const fn line_name(line: Option<Line>) -> &'static str {
    match line {
        None => "none",
        Some(line) => match (line.fate, line.key) {
            (Fate::Late, Key::Hash) => "late_press hash",
            (Fate::Late, Key::Backspace) => "late_press backspace",
            (Fate::Replaced(_), Key::Hash) => "replaced_press hash",
            (Fate::Replaced(_), Key::Backspace) => "replaced_press backspace",
            (Fate::Press(_), Key::Hash) => "press hash",
            (Fate::Press(_), Key::Backspace) => "press backspace",
        },
    }
}
