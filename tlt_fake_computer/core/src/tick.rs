//! The tick decision: which refresh tick a press lands on, if any.
//!
//! Step 5 of the arrival handler in `docs/10_internals/rust_pwm_plan.md`, as a
//! pure function so the native tests cover the tick math, the late case, and
//! the wrap-during-handler case.

//! needs a pass.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use crate::time::Micros;

/// A plan: the tick a press lands on, named for where its value is held.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Plan {
    /// The coming tick: write the register and the held word.
    Next(Micros),
    /// The tick after: write the held word only.
    After(Micros),
    /// The press's tick has already happened: write nothing, log it.
    Late(Micros),
}

/// The decision: the tick a press lands on.
///
/// From the arrival stamp and the wrap stamp, with the interval and processing
/// delay.
pub fn plan(_arrival: Micros, _stamp: Micros, _interval: u32, _delay: u32) -> Plan {
    todo!("tick decision, phase 1 second half")
}

/// Whether a wrap landed between two counter reads: a smaller second read.
pub const fn wrapped_between(first: u16, second: u16) -> bool {
    second < first
}
