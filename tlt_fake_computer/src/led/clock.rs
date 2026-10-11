//! Low word of the system time, read with no side effect.
//!
//! The arrival stamp's source, what Scribe places its deadlines against,
//! and what the slices are aligned to at boot.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use embassy_rp::pac;
use tlt_fake_core::Micros32;

/// Returns the low word of the current time, from `TIMERAWL`.
///
/// It has no side effect.
#[inline(always)]
pub(super) fn now() -> Micros32 {
    Micros32::new(pac::TIMER0.timerawl().read())
}
