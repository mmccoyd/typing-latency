//! Checks 1 to 4, the slices and DMA.
//!
//! The two slices wrap together and
//! the stamp steps with them, the ticks sit on the clock's multiples, the
//! copy lands in the register within Arrival's gap, and each write path's
//! level reaches the pin at the wrap.
//!
//! Check 6's send rides in check 4.
//!
//! Each relies on the one before, in the order `run` calls them.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use defmt::info;
use embassy_time::Instant;
use tlt_fake_core::{Key, Keypress, Plan, Span32};

use super::rig::{Cycles, Rig, SETTLE};
use super::{DELAY, INTERVAL};
use crate::led::arrival::KEYPRESSES;
use crate::led::clock;
use crate::led::pwm_slices::PwmSlices;
use crate::led::wrap::WRAP_STAMP;

/// Counter at which check 3's press is made: its delay ends past Next's tick,
/// so the plan is After and `commit` writes the held word alone.
const AFTER_PHASE: Span32 = INTERVAL.minus(DELAY).plus(SETTLE);

/// Counter at which check 3 starts spinning for the wrap, so the timed spin
/// starts within a few hundred microseconds of it.
const WRAP_APPROACH: Span32 = INTERVAL.minus(Span32::from_us(300));

// Check 3's press is made and committed before its approach to the wrap
const _: () = assert!(
    AFTER_PHASE.plus(SETTLE.times(2)).us() <= WRAP_APPROACH.us(),
    "check 3's press must come before its approach to the wrap"
);

/// Counter at which check 4's press is made: the middle of the room a Next
/// plan has, at least a millisecond before the wrap.
const NEXT_PHASE: Span32 = Span32::from_us(INTERVAL.minus(DELAY).us() / 2);

/// Wraps check 1 steps the stamp across.
const WRAP_SAMPLES: u32 = 3;

/// Check 1: the two slices wrap together, and the stamp steps one interval
/// per wrap.
///
/// Returns the largest step seen, so a stuck stamp reads 0 and a lost pulse
/// reads two intervals.
pub(super) async fn wrap_step(rig: &Rig<'_>) -> Span32 {
    slices_in_step(rig.slices());
    let mut prior = rig.after_next_wrap().await;
    let mut step = Span32::ZERO;
    for _ in 0..WRAP_SAMPLES {
        let stamp = rig.after_next_wrap().await;
        step = stamp.since(prior).max(step);
        prior = stamp;
    }
    step
}

/// Asserts the two counters agree, within the skew of the reads.
///
/// The timestamp slice is read on both sides of the LED slice, in one
/// critical section so no interrupt lands between; a wrap between the two
/// outer reads makes them incomparable, so the reads are taken again.
///
/// # Panics
///
/// When the LED counter isn't between the two timestamp counter reads.
fn slices_in_step(slices: &PwmSlices) {
    let (before, led, after) = loop {
        let reads @ (first, _, last) = critical_section::with(|_cs| {
            (
                slices.stamp_counter(),
                slices.led_counter(),
                slices.stamp_counter(),
            )
        });
        // No wrap between the outer reads when the last isn't the smaller
        if last >= first {
            break reads;
        }
    };
    defmt::assert!(
        before <= led && led <= after,
        "slices out of step: timestamp counter {}..{} around LED counter {}",
        before.us(),
        after.us(),
        led.us()
    );
}

/// Check 2: the ticks sit on the clock's multiples of the interval.
pub(super) fn tick_offset() -> Span32 {
    WRAP_STAMP.load().phase_in(INTERVAL)
}

/// Check 3: the copy lands in the register within the gap Arrival spins for.
///
/// A `#` planned for After puts its word in the held word alone; the cycles
/// from the next wrap until the register shows it are the copy's.
/// Returns the press too, for check 5.
///
/// # Panics
///
/// When the press isn't planned for After.
pub(super) async fn copy_lands(rig: &Rig<'_>) -> (Keypress, Cycles) {
    let press = rig.press_at_phase(AFTER_PHASE, Key::Hash).await;
    defmt::assert!(
        matches!(press.plan, Plan::After(_)),
        "check 3's press wasn't planned for After"
    );
    PwmSlices::commit(press.plan, press.key);

    // Close to the wrap on the timer, then the timed spin from RAM
    rig.until_phase(WRAP_APPROACH).await;
    let copy_cycles = rig.cycles_until_copy(press.key);
    (press, copy_cycles)
}

/// Check 4, with check 6's send: each path's level reaches the pin at the
/// wrap, not before.
///
/// First check 3's `#`, which the copy carried to the register, flips the
/// pin at its After tick. Then a backspace mid-period, planned for Next,
/// writes the register, and the pin holds the `#`'s level until the wrap.
/// The two flips are the pin's one-count lag in each direction.
/// The backspace's expectation prints before its commit, and the press goes
/// to Scribe at the commit, as Arrival's would.
///
/// # Panics
///
/// When the backspace isn't planned for Next, or the Keypress channel is
/// full.
pub(super) async fn write_lands_at_wrap(rig: &Rig<'_>) -> WriteLanding {
    // The `#` reaches the pin at check 3's After tick, the next wrap, which
    // also puts this press's tick past it
    rig.until_phase(WRAP_APPROACH).await;
    let copy_flip_at = rig.counter_at_pin_flip();

    let press = rig.press_at_phase(NEXT_PHASE, Key::Backspace).await;
    let Plan::Next(tick) = press.plan else {
        defmt::panic!("check 4's press wasn't planned for Next");
    };

    // The expectation, in `press`'s fields; the tick is placed from the
    // arrival, since it's still ahead of now
    let now = Instant::now();
    let tick_at = clock::place(tick, press.arrival, now);
    info!(
        "event=sys_check_expect key={} arrival_us={} tick_us={} latency_us={}",
        press.key.name(),
        clock::widen(press.arrival, now).as_micros(),
        tick_at.as_micros(),
        tick.since(press.arrival).us()
    );

    PwmSlices::commit(press.plan, press.key);
    defmt::assert!(
        KEYPRESSES.try_send(press).is_ok(),
        "the Keypress channel is full before USB has started"
    );
    let write_flip_at = rig.counter_at_pin_flip();
    WriteLanding {
        press,
        tick_at,
        copy_flip_at,
        write_flip_at,
    }
}

/// What check 4 hands on: its backspace for checks 5 and 6, and the
/// counter at each flip for the results line.
pub(super) struct WriteLanding {
    /// The backspace, planned for Next and sent to Scribe.
    #[expect(
        dead_code,
        reason = "check 5 takes it once `Scribe` has bodies, phase 4"
    )]
    pub press: Keypress,
    /// The backspace's tick, placed as an `Instant`, for check 6's wait.
    pub tick_at: Instant,
    /// The LED counter when check 3's `#`, carried by the copy, reached
    /// the pin.
    pub copy_flip_at: u16,
    /// The LED counter when the backspace, written to the register,
    /// reached the pin.
    pub write_flip_at: u16,
}
