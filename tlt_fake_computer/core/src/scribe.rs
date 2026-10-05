//! Scribe's bookkeeping: `replaced_press` and late presses.
//!
//! A pure state machine over Keypresses.
//! The task in the firmware feeds it one `Keypress`
//! at a time and prints what it returns.
//!
//! Body lands in phase 4.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use crate::press::Keypress;

/// Scribe's state: The last press it knew about as still pending for its tick.
///
/// Repeats never reach Scribe; Arrival sends only new presses.
#[derive(Debug, Default)]
#[expect(dead_code)] // fields are read once `observe` has a body
pub struct Scribe {
    /// The press that was pending for its tick, for `replaced_press` handling.
    pending: Option<Keypress>,
}

/// What a `Keypress` means once bookkeeping has seen it.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Outcome {
    /// A press for a tick.
    ///
    /// Any earlier press for that tick was replaced and is logged as such.
    Press {
        /// The Keypress that got replaced.
        replaced: Option<Keypress>,
    },
    /// A late press, logged and dropped.
    Late,
}

impl Scribe {
    /// A fresh Scribe, with no press pending.
    pub const fn new() -> Self {
        Scribe { pending: None }
    }

    /// Takes one `Keypress` and says what to log for it.
    pub fn observe(&mut self, _keypress: Keypress) -> Outcome {
        todo!("replaced_press, phase 4")
    }
}
