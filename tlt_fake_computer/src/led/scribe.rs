//! Scribe: the task that logs each press after its tick.
//!
//! Arrival sends each `Keypress` as its report comes in, and its tick is up
//! to the processing delay plus a refresh interval later: 16 ms at the
//! default parameters, 40 ms at the top of their ranges.
//! A press is settled a processing delay before its tick, since nothing
//! arriving later can take that tick.
//! Scribe waits on past the tick all the same: `press` prints then anyway,
//! and every time it handles is then behind now.
//!
//! The task takes each `Keypress` off the channel as it comes and hands it
//! to [`tlt_fake_core::led::scribe::Scribe`], which keeps the ones still waiting,
//! two at most. So the channel only has to cover thread-mode scheduling.
//!
//! This side has everything with a side effect: the channel, the clock and
//! its one timer, the reads of the stamp and pin, and the print.
//! `Scribe` has the state and the rules.
//!
//! Receives and drops until phase 4, when `log_presses` takes over.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use defmt::{debug, info};
use embassy_time::{Instant, TimeoutError, with_deadline};
use tlt_fake_core::Micros32;
use tlt_fake_core::led::scribe::{Line, LineKind, Scribe};

use super::arrival::KEYPRESSES;
use super::pwm_slices::PwmSlices;
use super::wrap::WRAP_STAMP;

/// Scribe: prints `Keypress` log lines. Woken by `Keypress` or timer.
///
/// The lines it prints are `press`, `replaced_press`, `late_press`,
/// and in a debug build `debug_press`.
///
/// Receives and drops for now. In phase 4 its body becomes `log_presses`,
/// and it takes the `&'static PwmSlices` that needs.
#[embassy_executor::task]
pub(crate) async fn scribe() {
    loop {
        let _keypress = KEYPRESSES.receive().await;
    }
}

/// The press log: feeds core `Scribe` each event and prints what it answers.
///
/// One wait per pass: the next `Keypress`, under a deadline when a press is
/// waiting for its tick.
#[expect(
    dead_code,
    reason = "the `scribe` task runs it once its steps have bodies, phase 4"
)]
async fn log_presses(slices: &'static PwmSlices) -> ! {
    let mut scribe = Scribe::new();
    loop {
        let line = match scribe.next_tick() {
            // Nothing prior waiting in Scribe:
            // Sleep on channel only, then forward its Keypress to Scribe.
            None => scribe.observe(KEYPRESSES.receive().await),

            // Something waiting in Scribe: sleep on timeout and channel.
            // `with_deadline` polls the receive first, so a passed deadline is
            // taken only once the channel is empty.
            // `tick_passed` relies on that: a replacer still in the channel
            // is observed before it.
            // Dropping the receive on a timeout loses nothing, as a
            // `Keypress` leaves the channel only in the poll that returns it.
            Some(tick) => match with_deadline(just_past(tick), KEYPRESSES.receive()).await {
                Ok(keypress) => scribe.observe(keypress),
                Err(TimeoutError) => scribe.tick_passed(),
            },
        };

        if let Some(line) = line {
            print(line, slices);
        }
    }
}

/// The time just past a tick time, as a deadline on the executor's clock.
///
/// Past it by a margin, so the tick's wrap, copy, and stamp have landed
/// before the stamp and pin are read for `debug_press`.
///
/// The time is usually ahead of now, where `Micros32::widen` can't take it,
/// so the deadline is built as now plus the span to it plus the margin.
/// It can also be behind now, when the task was held up or a `Keypress`
/// won the last wait; the deadline has then passed, and the wait ends at once.
fn just_past(_tick: Micros32) -> Instant {
    todo!("now, plus the span to the time or less the span since it, plus a margin, phase 4")
}

/// Prints the press line variants.
///
/// The press lines are parsed by the acceptance analysis, so their field
/// names and units are an interface.
/// `docs/09_reference/swd_log.md` is the contract,
/// and its examples are what the parser is tested against.
///
/// The tick is placed from the arrival rather than widened, since for a
/// `replaced_press` it's still ahead, past what `widen` takes.
fn print(line: Line, slices: &PwmSlices) {
    let now_us = Instant::now().as_micros();
    let press = line.press;
    let arrival_us = press.arrival.widen(now_us);
    // `late_press`: a press whose tick had gone when it arrived, so its plan
    // carries none to print; `fake_us` is now
    let Some(tick) = press.plan.tick() else {
        info!(
            "event=late_press key={} arrival_us={} fake_us={}",
            press.key.name(),
            arrival_us,
            now_us
        );
        return;
    };
    let tick_delta_us = u64::from(tick.since(press.arrival));
    #[expect(
        clippy::arithmetic_side_effects,
        reason = "u64 microseconds; a sum past 2^64 is 584 thousand years"
    )]
    let tick_us = arrival_us + tick_delta_us;
    match line.kind {
        // Printed above, from the plan: the late press is the one with no tick
        LineKind::Late => {}
        // `replaced_press`: a press whose tick a later press took
        LineKind::Replaced => info!(
            "event=replaced_press key={} arrival_us={} tick_us={}",
            press.key.name(),
            arrival_us,
            tick_us
        ),
        // `press`: the press that held its tick; the created latency is the
        // tick delta. Then `debug_press`, what the hardware did at that tick,
        // read here, after it: a `wrap_us` equal to `tick_us` means the tick
        // landed when planned.
        LineKind::Press => {
            info!(
                "event=press key={} arrival_us={} frame={} tick_us={} latency_us={}",
                press.key.name(),
                arrival_us,
                press.usb_frame,
                tick_us,
                tick_delta_us
            );
            let wrap_us = WRAP_STAMP.load().widen(now_us);
            let pin = if slices.pin_is_high() { "high" } else { "low" };
            debug!(
                "event=debug_press key={} tick_us={} wrap_us={} pin={}",
                press.key.name(),
                tick_us,
                wrap_us,
                pin
            );
        }
    }
}
