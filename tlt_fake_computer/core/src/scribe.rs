//! Scribe's bookkeeping: which `Line` each `Keypress` sends to the log.
//!
//! Arrival sends one `Keypress` per new press, via the channel and the task.
//! A `Keypress` has two moments, received and tick passed and
//! each ends as one `Line`, of a `LineKind`:
//!
//! -   `Late`:
//!     Arrival found its tick already gone,
//!     and marked its `Keypress.plan` as `Plan::Late`.
//!     Known when it's received.
//! -   `Replaced`:
//!     A later press took its tick.
//!     Known when that later press arrives.
//! -   `Press`:
//!     Held its tick and set the LED.
//!     Known after the tick.
//!
//! What the bookkeeping can rely on:
//!
//! -   Planned ticks never go backward.
//!     The tick is the first at or after arrival plus delay, so a later
//!     arrival gets the same tick or a later one.
//!     Only the press that follows a press can replace it.
//! -   A late press replaces nothing.
//!     Its tick has gone, and the press before it already set the LED.
//! -   Once a tick has passed, its press is settled.
//!     A press for that tick arrived at least the processing delay before
//!     it, so every `Keypress` that could replace it has been sent;
//!     one sent later with the same tick is late.
//! -   At most two ticks have a press waiting, Next's and After's,
//!     since the delay is at most one refresh interval.
//!
//! How the task in the firmware and this module relate:
//!
//! -   The task has everything with a side effect: the channel, the clock
//!     and its one timer, the reads of the stamp and pin, and the print.
//! -   `Scribe` has the state, up to two waiting presses, and the rules.
//!     It reads no clock; it takes the task's word that a tick passed.
//!
//! The interface `Scribe` provides to the task; `Scribe` calls nothing:
//!
//! -   `observe` takes a `Keypress`, mostly to add to the state,
//!     though a `Line` return is possible.
//! -   `tick_passed`, to get outputs when the wait runs out
//!     with no `Keypress` ready that would warrant an `observe` call.
//! -   `next_tick`, to find when the task should next ask,
//!     called before the task waits.
//!     The query changes nothing.
//!
//! Bodies land in phase 4.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use crate::press::Keypress;
use crate::time::Micros32;

/// Scribe's state: the presses waiting for their ticks.
///
/// Repeats never reach Scribe; Arrival sends only new presses.
#[derive(Debug, Default)]
#[expect(
    dead_code,
    reason = "read once `observe` and `tick_passed` have bodies, phase 4"
)]
#[expect(
    missing_copy_implementations,
    reason = "state mutated in place; a copy would fork the waiting presses"
)]
pub struct Scribe {
    /// The waiting presses, oldest first: Next's, then After's.
    ///
    /// Their ticks differ, and a `None` is never ahead of a `Some`.
    waiting: [Option<Keypress>; 2],
}

/// A print line: a `Keypress` whose fate is known, and what that fate is.
///
/// The task adds what only the device has: the 64-bit times, `fake_us`,
/// and for a `Press` the stamp and pin reads of its `debug_press`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Line {
    /// Which line the press gets.
    pub kind: LineKind,
    /// The press the line is about.
    pub press: Keypress,
}

/// The fates a `Keypress` can have, one line each.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum LineKind {
    /// Its tick had gone when it arrived.
    Late,
    /// A later press took its tick.
    Replaced,
    /// It held its tick and set the LED.
    Press,
}

impl Scribe {
    /// A fresh Scribe, with no press waiting.
    pub const fn new() -> Self {
        Self {
            waiting: [None, None],
        }
    }

    /// Gives Scribe a new `Keypress`.
    ///
    /// Returns any line due to print now.
    ///
    /// Mostly returns `None`, and the press waits for its tick.
    /// A `Replaced` line for the waiting press whose tick it takes,
    /// or a `Late` line for itself when its own tick has gone.
    ///
    /// It can be handed a `Keypress` for a later tick while the oldest waiting
    /// press's tick has already passed, if the task was held up.
    ///
    /// An edge case is being given a late press when Scribe already
    /// holds two presses whose ticks have passed.
    /// It returns a `Line` for the late press.
    /// Calling `next_tick()` would immediately signal that
    /// more `Line`s remained for `tick_passed` to retrieve.
    pub fn observe(&mut self, _keypress: Keypress) -> Option<Line> {
        todo!("replaced_press and late_press, phase 4")
    }

    /// The next tick: the one to wake after, the oldest waiting press's.
    ///
    /// `None` when no press is waiting. Changes nothing.
    pub fn next_tick(&self) -> Option<Micros32> {
        todo!("the oldest waiting press's tick, phase 4")
    }

    /// Settles the oldest waiting press, its tick having passed.
    ///
    /// Call it only when no `Keypress` is ready.
    /// One still in the channel may replace the waiting press,
    /// so `observe` has to see it first.
    ///
    /// Returns the press's `Press` line, or `None` if no press was waiting.
    pub fn tick_passed(&mut self) -> Option<Line> {
        todo!("press, phase 4")
    }
}
