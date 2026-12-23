//! Task logging each press after its tick.
//!
//! `Scribe` reads each [`tlt_fake_core::led::press::Keypress`]
//! off the [`KEYPRESSES`] channel.
//! It logs each after its planned LED tick.
//!
//! Every time it logs is behind the current time.
//!
//! The task takes each `Keypress` off the channel as it comes and hands it
//! to [`tlt_fake_core::led::scribe::Scribe`],
//! which keeps the ones still waiting, two at most.
//! So the channel only has to cover thread-mode scheduling.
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
use tlt_fake_core::led::scribe::{Fate, Line, Scribe};

use super::arrival::KEYPRESSES;
use super::clock;
use super::pwm_slices::PwmSlices;
use super::wrap::WRAP_STAMP;

/// Scribe that prints `Keypress` log lines. Woken by `Keypress` or timer.
///
/// The lines it prints are `press`, `replaced_press`, `late_press`,
/// and, when the log filter admits `debug`, `debug_press`.
///
/// Receives and drops until phase 4, then its body becomes `log_presses`,
/// and it takes the `&'static PwmSlices` that needs.
#[embassy_executor::task]
pub(crate) async fn scribe() -> ! {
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
/// # Panics
///
/// As `clock::widen` and `clock::place`: an arrival not within a minute
/// before now, a `Press` tick that isn't either, or a tick before its
/// arrival.
fn print(line: Line, slices: &PwmSlices) {
    let now = Instant::now();
    let arrival = clock::widen(line.arrival, now);
    let key = line.key.name();
    match line.fate {
        // `late_press`: its tick had gone when it arrived, so there's none to
        // print; `fake_us` is now
        Fate::Late => info!(
            "event=late_press key={} arrival_us={} fake_us={}",
            key,
            arrival.as_micros(),
            now.as_micros()
        ),
        // `replaced_press`: the tick a later press took, still ahead of now,
        // so placed from the arrival rather than widened
        Fate::Replaced(tick) => info!(
            "event=replaced_press key={} arrival_us={} tick_us={}",
            key,
            arrival.as_micros(),
            clock::place(tick, line.arrival, now).as_micros()
        ),
        // `press`: the press that held its tick; the created latency is the
        // tick delta.
        //
        // `debug_press` line data is also collected for
        // what the hardware did on its most recent tick,
        // which should be the press's tick.
        // Read here, after it: a `wrap_us` equal to `tick_us` means the tick
        // landed when planned.
        // `fake_us` is now, so a later `wrap_us` can be told apart
        // from a print that ran late.
        Fate::Press(tick) => {
            let tick_at = clock::widen(tick, now);
            info!(
                "event=press key={} arrival_us={} frame={} tick_us={} latency_us={}",
                key,
                arrival.as_micros(),
                line.usb_frame,
                tick_at.as_micros(),
                tick.since(line.arrival).us()
            );
            let wrap_at = clock::widen(WRAP_STAMP.load(), now);
            let pin = if slices.pin_is_high() { "high" } else { "low" };
            debug!(
                "event=debug_press key={} tick_us={} wrap_us={} pin={} fake_us={}",
                key,
                tick_at.as_micros(),
                wrap_at.as_micros(),
                pin,
                now.as_micros()
            );
        }
    }
}
