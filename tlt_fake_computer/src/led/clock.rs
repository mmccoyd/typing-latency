//! The clock: the system timer's low word, read with no side effect.
//!
//! The arrival stamp's source, and what Scribe places its deadlines against.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use embassy_rp::pac;
use tlt_fake_core::Micros32;

/// The time now: `TIMERAWL`, the timer's low word.
///
/// It has no side effect, and is also the arrival stamp's source.
#[expect(
    dead_code,
    reason = "Arrival's stamp and Scribe's just_past call it in phase 4"
)]
pub(super) fn now() -> Micros32 {
    Micros32::new(pac::TIMER0.timerawl().read())
}
