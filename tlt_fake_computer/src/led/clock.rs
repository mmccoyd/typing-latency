//! The timer: its low word, read with no side effect, and the crossings
//! between that word and Embassy's `Instant`.
//!
//! The low word is the arrival stamp's source and what the slices are
//! aligned to at boot.
//! Embassy's time driver reads the same `TIMER0` word at a 1 MHz tick, so
//! a `Micros32` is the low word of an `Instant` and a `Span32` is a
//! `Duration`, with nothing to scale; Scribe and the system check cross
//! here to log and to wait.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use embassy_rp::pac;
use embassy_time::{Duration, Instant};
use tlt_fake_core::{Micros32, Span32};

/// Returns the low word of the current time, from `TIMERAWL`.
///
/// It has no side effect.
#[inline(always)]
pub(super) fn now() -> Micros32 {
    Micros32::new(pac::TIMER0.timerawl().read())
}

/// A recent stamp as a full time, given the clock now.
///
/// # Panics
///
/// As `Micros32::widen`: a stamp not within a minute before now.
pub(super) const fn widen(stamp: Micros32, now: Instant) -> Instant {
    Instant::from_micros(stamp.widen(now.as_micros()))
}

/// The low word of a time on the executor's clock.
///
/// For comparing a stamp against one `Instant::now()` read with
/// `at_or_before`, so a wait's deadline and its low word agree.
#[expect(
    dead_code,
    reason = "just_past places a tick against its one clock read, phase 4"
)]
pub(super) const fn low_word(now: Instant) -> Micros32 {
    Micros32::low_word(now.as_micros())
}

/// A span as a length on the executor's timer.
pub(super) const fn duration(span: Span32) -> Duration {
    Duration::from_micros(span.us() as u64)
}

/// A stamp still ahead of now, placed from one behind it: the anchor
/// widened, plus the span from the anchor to the stamp.
///
/// `widen` takes only a stamp behind now, which a tick not yet reached
/// isn't; the press's arrival is.
///
/// # Panics
///
/// As `widen` on the anchor, and as `Micros32::since` when the stamp is
/// before the anchor.
pub(super) fn place(stamp: Micros32, anchor: Micros32, now: Instant) -> Instant {
    widen(anchor, now) + duration(stamp.since(anchor))
}
