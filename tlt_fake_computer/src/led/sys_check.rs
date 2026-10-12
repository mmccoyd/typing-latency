//! Verifies the hardware facts the LED path builds on.
//!
//! Runs once before USB starts, in a debug build, with Scribe the only other
//! task up, and reports a bracket of `sys_check` lines. Stands in for Arrival
//! with synthetic presses through the real decision function and write path,
//! and sends one of those presses on through Scribe.
//! For the checks, their fields, and what they expect, see
//! `docs/10_internals/sys_check.md`.
//!
//! This module holds `run` and the results line; the folder below it holds
//! the parts: `state`, the bracket's start and end lines; `rig`, the waits,
//! synthetic presses, and timed spins the checks are run with; `slices`,
//! checks 1 to 4; and `scribe_seam`, check 5.
//!
//! Check 5, the seam with `core`'s `Scribe`, is written but not run until
//! `Scribe`'s methods have bodies, phase 4; until then the Scribe task also
//! drops the press check 6 sends it, so no `press` line follows the
//! `sys_check_expect` line.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

mod rig;
mod scribe_seam;
mod slices;
mod state;

use defmt::{Format, info};
use embassy_time::Timer;
use tlt_fake_core::{Span32, params};

use super::clock;
use super::pwm_slices::PwmSlices;
use super::wrap::Wrap;
use rig::{CycleCounter, Cycles};
use slices::{copy_lands, tick_offset, wrap_step, write_lands_at_wrap};
use state::{PathState, arrival_placement};

/// The refresh interval.
pub(super) const INTERVAL: Span32 = params::LED_REFRESH_INTERVAL.span();

/// The processing delay.
pub(super) const DELAY: Span32 = params::INPUT_PROCESSING_DELAY.span();

// The check needs room in a period for a press planned for Next: check 4's
// press lands mid-way through that room, with a margin for the timer's wake.
const _: () = assert!(
    INTERVAL.minus(DELAY).us() >= 1_000,
    "the system check needs INPUT_PROCESSING_DELAY_US at least 1000 under \
     LED_REFRESH_INTERVAL_US; a release build has no check"
);

/// How long check 6 waits past its press's tick, three intervals, so Scribe's
/// lines land before the results line.
const SCRIBE_SETTLE: Span32 = INTERVAL.times(3);

/// The results line: the five measured values, printed as this struct.
///
/// Its fields print as `field: value` in braces, the one line in the log
/// shaped so; `docs/09_reference/swd_log.md` has the example.
#[derive(Format)]
struct SysCheck {
    /// Check 1: the stamp's step across a wrap, expected the interval.
    wrap_step_us: u32,
    /// Check 2: the stamp modulo the interval, expected 0 or 1.
    offset_us: u32,
    /// Check 3: cycles from the wrap until the copy shows in the register.
    copy_cycles: Cycles,
    /// Check 4: the LED counter when check 3's `#`, carried by the copy,
    /// reached the pin; expected 0 or 1.
    copy_flip_at: u16,
    /// Check 4: the LED counter when the backspace, written to the
    /// register, reached the pin; expected 0 or 1.
    write_flip_at: u16,
}

/// Runs the check, printing the bracket.
///
/// Takes the running slices and armed channels, so it can't run before
/// either. `main` awaits it after Scribe is spawned.
pub(crate) async fn run(slices: &PwmSlices, _wrap: &Wrap) {
    // The counter first, so check 3 has it; then the state the path starts in
    let cycles = CycleCounter::start();
    let state = PathState::read(slices).await;
    info!(
        "event=sys_check_start {} arrival={}",
        state,
        arrival_placement()
    );

    // Checks 1 to 4, each relying on the one before
    let wrap_step_us = wrap_step(slices).await.us();
    let offset_us = tick_offset().us();
    let (first, copy_cycles) = copy_lands(slices, cycles).await;
    let (second, tick_at, copy_flip_at, write_flip_at) = write_lands_at_wrap(slices).await;

    // Check 5, `scribe_seam::check(first, second)`, runs once `Scribe` has
    // bodies, phase 4
    let _ = (first, second);

    // Check 6: Scribe's lines for the second press land before the results
    Timer::at(tick_at + clock::duration(SCRIBE_SETTLE)).await;

    let results = SysCheck {
        wrap_step_us,
        offset_us,
        copy_cycles,
        copy_flip_at,
        write_flip_at,
    };
    info!("event=sys_check {}", results);
    let end_state = PathState::read(slices).await;
    info!("event=sys_check_end {}", end_state);
}
