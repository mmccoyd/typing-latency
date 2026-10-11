//! The system check: verifies the hardware facts the LED path builds on.
//!
//! Runs once before USB starts, in a debug build, with Scribe the only other
//! task up, and reports a bracket of `sys_check` lines. Stands in for Arrival
//! with synthetic presses through the real decision function and write path,
//! and sends one of those presses on through Scribe.
//! For the checks, their fields, and what they expect, see
//! `docs/10_internals/sys_check.md`.
//!
//! Check 5, the seam with `core`'s `Scribe`, is written but not run until
//! `Scribe`'s methods have bodies, phase 4; until then the Scribe task also
//! drops the press check 6 sends it, so no `press` line follows the
//! `sys_check_expect` line.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use core::sync::atomic::{Ordering, compiler_fence};

use cortex_m::peripheral::DWT;
use defmt::{Format, info};
use embassy_time::{Instant, Timer};
use tlt_fake_core::led::scribe::{Fate, Line, Scribe};
use tlt_fake_core::led::tick::wrapped_between;
use tlt_fake_core::{Key, Keypress, Micros32, Plan, Span32, UsbReport, params};

use super::arrival::{Arrival, KEYPRESSES};
use super::clock;
use super::pwm_slices::PwmSlices;
use super::wrap::{WRAP_STAMP, Wrap};

/// The refresh interval.
const INTERVAL: Span32 = params::LED_REFRESH_INTERVAL.span();

/// The processing delay.
const DELAY: Span32 = params::INPUT_PROCESSING_DELAY.span();

// The check needs room in a period for a press planned for Next: check 4's
// press lands mid-way through that room, with a margin for the timer's wake.
const _: () = assert!(
    INTERVAL.minus(DELAY).us() >= 1_000,
    "the system check needs INPUT_PROCESSING_DELAY_US at least 1000 under \
     LED_REFRESH_INTERVAL_US; a release build has no check"
);

/// How long the timer waits past a counter target, covering its wake.
const SETTLE: Span32 = Span32::from_us(100);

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

/// Passes check 3 spins for the copy before giving up: hundreds of
/// microseconds against an expectation of under one.
const COPY_SPIN_PASSES: u32 = 10_000;

/// Passes check 4 spins for the pin to flip: past a whole interval at a few
/// cycles a pass.
const FLIP_SPIN_PASSES: u32 = 4_000_000;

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

/// A span in M33 cycles, or none where the chip has no cycle counter.
#[derive(Clone, Copy, Format)]
enum Cycles {
    /// The count between two reads of `CYCCNT`.
    Count(u32),
    /// `CYCCNT` isn't implemented, and the method is reassessed.
    Unavailable,
}

/// The M33's cycle counter, `CYCCNT`, as the check found it.
#[derive(Clone, Copy)]
enum CycleCounter {
    /// Present and enabled by the check, counting from then.
    Running,
    /// Not implemented: every span is [`Cycles::Unavailable`].
    Absent,
}

impl CycleCounter {
    /// Enables the counter, if the chip has one.
    ///
    /// Trace is off after a power-on reset with no debugger attached, and the
    /// counter may ignore its enable without it, so both are set here.
    fn start() -> Self {
        if !DWT::has_cycle_counter() {
            return Self::Absent;
        }
        // Embassy leaves the core peripherals untaken on the RP2350
        let mut core = cortex_m::Peripherals::take()
            .expect("the core peripherals are free until the check takes them");
        core.DCB.enable_trace();
        core.DWT.enable_cycle_counter();
        Self::Running
    }

    /// The span between two `CYCCNT` reads, as the results line prints it.
    const fn span(self, start: u32, end: u32) -> Cycles {
        match self {
            Self::Running => Cycles::Count(end.wrapping_sub(start)),
            Self::Absent => Cycles::Unavailable,
        }
    }
}

/// The path's state, as both bracket lines print it.
///
/// Read the same way at the start and the end, so the two compare by eye.
struct PathState {
    /// The compare register's key, Next's plan.
    next: Option<Key>,
    /// The held word's key, After's plan, read after a wrap copied it in.
    held: Option<Key>,
    /// The LED pin's level after that wrap: the old `next`'s level.
    pin_high: bool,
    /// Keypresses in the channel, waiting for Scribe.
    waiting: usize,
}

impl PathState {
    /// Reads the state, taking one wrap.
    ///
    /// The held word has no reader by design, so the register is read, then
    /// after a wrap read again as `held`, the copy having moved the word in.
    /// The pin then shows the first read's level, which confirms it.
    async fn read(slices: &PwmSlices) -> Self {
        let next = register_key(slices);
        after_next_wrap(slices).await;
        Self {
            next,
            held: register_key(slices),
            pin_high: slices.pin_is_high(),
            waiting: KEYPRESSES.len(),
        }
    }
}

impl Format for PathState {
    fn format(&self, f: defmt::Formatter<'_>) {
        defmt::write!(
            f,
            "next={} held={} pin={} waiting={}",
            level_name(self.next),
            level_name(self.held),
            if self.pin_high { "high" } else { "low" },
            self.waiting
        );
    }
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
    let offset_us = tick_offset();
    let (first, copy_cycles) = copy_lands(slices, cycles).await;
    let (second, tick_us, copy_flip_at, write_flip_at) = write_lands_at_wrap(slices).await;

    // Check 5, `scribe_seam(first, second)`, runs once `Scribe` has bodies,
    // phase 4
    let _ = (first, second);

    // Check 6: Scribe's lines for the second press land before the results
    Timer::at(Instant::from_micros(
        tick_us.saturating_add(u64::from(SCRIBE_SETTLE.us())),
    ))
    .await;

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

/// Check 1: the two slices wrap together, and the stamp steps one interval
/// per wrap.
///
/// Returns the largest step seen, so a stuck stamp reads 0 and a lost pulse
/// reads two intervals.
async fn wrap_step(slices: &PwmSlices) -> Span32 {
    slices_in_step(slices);
    let mut prior = after_next_wrap(slices).await;
    let mut step = Span32::from_us(0);
    for _ in 0..WRAP_SAMPLES {
        let stamp = after_next_wrap(slices).await;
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
fn slices_in_step(slices: &PwmSlices) {
    let (before, led, after) = loop {
        let reads = critical_section::with(|_cs| {
            (
                slices.stamp_counter(),
                slices.led_counter(),
                slices.stamp_counter(),
            )
        });
        if !wrapped_between(reads.0, reads.2) {
            break reads;
        }
    };
    defmt::assert!(
        before <= led && led <= after,
        "slices out of step: timestamp counter {}..{} around LED counter {}",
        before,
        after,
        led
    );
}

/// Check 2: the ticks sit on the clock's multiples of the interval.
fn tick_offset() -> u32 {
    #[expect(
        clippy::arithmetic_side_effects,
        reason = "the interval is a build parameter of at least 2 ms"
    )]
    let offset_us = WRAP_STAMP.load().raw() % INTERVAL.us();
    offset_us
}

/// Check 3: the copy lands in the register within the gap Arrival spins for.
///
/// A `#` planned for After puts its word in the held word alone; the cycles
/// from the next wrap until the register shows it are the copy's.
/// Returns the press too, for check 5.
async fn copy_lands(slices: &PwmSlices, cycles: CycleCounter) -> (Keypress, Cycles) {
    let press = press_at_phase(slices, AFTER_PHASE, Key::Hash).await;
    defmt::assert!(
        matches!(press.plan, Plan::After(_)),
        "check 3's press wasn't planned for After"
    );
    PwmSlices::commit(press.plan, press.key);

    // Close to the wrap on the timer, then the timed spin from RAM
    until_phase(slices, WRAP_APPROACH).await;
    let copy_cycles = cycles_until_copy(slices, press.key, cycles);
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
/// Returns the press and its tick's 64-bit time, for checks 5 and 6, then
/// the counter at each flip.
async fn write_lands_at_wrap(slices: &PwmSlices) -> (Keypress, u64, u16, u16) {
    // The `#` reaches the pin at check 3's After tick, the next wrap, which
    // also puts this press's tick past it
    until_phase(slices, WRAP_APPROACH).await;
    let copy_flip_at = counter_at_pin_flip(slices);

    let press = press_at_phase(slices, NEXT_PHASE, Key::Backspace).await;
    let Plan::Next(tick) = press.plan else {
        defmt::panic!("check 4's press wasn't planned for Next");
    };

    // The expectation, in `press`'s fields; the tick is placed from the
    // arrival, since it's still ahead of now
    let arrival_us = press.arrival.widen(Instant::now().as_micros());
    let latency = tick.since(press.arrival);
    let tick_us = arrival_us.saturating_add(u64::from(latency.us()));
    info!(
        "event=sys_check_expect key={} arrival_us={} tick_us={} latency_us={}",
        press.key.name(),
        arrival_us,
        tick_us,
        latency.us()
    );

    PwmSlices::commit(press.plan, press.key);
    defmt::assert!(
        KEYPRESSES.try_send(press).is_ok(),
        "the Keypress channel is full before USB has started"
    );
    let write_flip_at = counter_at_pin_flip(slices);
    (press, tick_us, copy_flip_at, write_flip_at)
}

/// Check 5: `core`'s `Scribe` sees the two presses as the check planned them.
///
/// Their ticks differ, so each `observe` holds its press, and the two
/// `tick_passed` calls settle them in order. A mismatch halts the board with
/// an `error` line naming the call, so the bracket never closes.
#[expect(
    dead_code,
    reason = "run calls it once `Scribe`'s methods have bodies, phase 4"
)]
fn scribe_seam(first: Keypress, second: Keypress) {
    let mut scribe = Scribe::new();
    for press in [first, second] {
        let line = scribe.observe(press);
        defmt::assert!(
            line.is_none(),
            "event=sys_check_error call=observe returned={}",
            line_name(line)
        );
    }
    for press in [first, second] {
        // The press's own line, with its planned tick held; the check planned
        // both presses ahead, so a plan with no tick is itself a failure
        let expected = press.plan.tick().map(|tick| Line {
            fate: Fate::Press(tick),
            key: press.key,
            arrival: press.arrival,
            usb_frame: press.usb_frame,
        });
        let line = scribe.tick_passed();
        defmt::assert!(
            expected.is_some_and(|expected| line == Some(expected)),
            "event=sys_check_error call=tick_passed returned={}",
            line_name(line)
        );
    }
}

/// Makes a synthetic press at a counter phase, planned as Arrival would.
///
/// The arrival is now, so Scribe can widen it; the frame is 0, since USB
/// hasn't started; the report is the key as the tester sends it.
async fn press_at_phase(slices: &PwmSlices, phase: Span32, key: Key) -> Keypress {
    until_phase(slices, phase).await;
    let arrival = clock::now();
    let plan = Arrival::PLANNER.plan(arrival, WRAP_STAMP.load());
    Keypress {
        key,
        arrival,
        plan,
        usb_frame: 0,
        usb_report: UsbReport::pressing(key),
    }
}

/// Waits on the timer until the LED counter is just past a phase.
///
/// Around the wrap when the phase is behind the counter.
async fn until_phase(slices: &PwmSlices, phase: Span32) {
    let counter = Span32::from_us(u32::from(slices.led_counter()));
    let to_phase = if counter < phase {
        phase.minus(counter)
    } else {
        INTERVAL.plus(phase).minus(counter)
    };
    Timer::after_micros(u64::from(to_phase.plus(SETTLE).us())).await;
}

/// Waits on the timer until just past the next wrap, returning the stamp.
///
/// Not a wait on the stamp itself, so a stamp that doesn't move shows in
/// check 1 rather than hanging the check.
async fn after_next_wrap(slices: &PwmSlices) -> Micros32 {
    // The counter runs to TOP, the interval less one, so it's under the interval
    let counter = Span32::from_us(u32::from(slices.led_counter()));
    let remaining = INTERVAL.minus(counter);
    Timer::after_micros(u64::from(remaining.plus(SETTLE).us())).await;
    WRAP_STAMP.load()
}

/// Cycles from the wrap until the register holds a key's word.
///
/// Spins for the wrap, the counter dropping, then times the spin on the
/// register. Runs from RAM, like Arrival's handler, so a flash fetch isn't
/// in the count; the fences keep the reads inside the two counter reads.
/// A copy that never lands counts the spin's bound.
#[inline(never)]
#[unsafe(link_section = ".data.ram_func")]
fn cycles_until_copy(slices: &PwmSlices, key: Key, cycles: CycleCounter) -> Cycles {
    let before = PwmSlices::counter();
    while !wrapped_between(before, PwmSlices::counter()) {}

    compiler_fence(Ordering::SeqCst);
    let start = DWT::cycle_count();
    let mut passes: u32 = 0;
    while !slices.next_is(key) && passes < COPY_SPIN_PASSES {
        passes = passes.wrapping_add(1);
    }
    let end = DWT::cycle_count();
    compiler_fence(Ordering::SeqCst);

    cycles.span(start, end)
}

/// The LED counter when the pin's level changes.
///
/// Runs from RAM, so the counter read follows the flip by a pass and not a
/// flash fetch. A pin that never flips returns the counter at the bound.
#[inline(never)]
#[unsafe(link_section = ".data.ram_func")]
fn counter_at_pin_flip(slices: &PwmSlices) -> u16 {
    let before = slices.pin_is_high();
    let mut passes: u32 = 0;
    while slices.pin_is_high() == before && passes < FLIP_SPIN_PASSES {
        passes = passes.wrapping_add(1);
    }
    PwmSlices::counter()
}

/// The key whose word the compare register holds, if it's either's.
fn register_key(slices: &PwmSlices) -> Option<Key> {
    [Key::Hash, Key::Backspace]
        .into_iter()
        .find(|&key| slices.next_is(key))
}

/// A register's key by the spec's name, `char` or `blank`.
const fn level_name(key: Option<Key>) -> &'static str {
    match key {
        Some(Key::Hash) => "char",
        Some(Key::Backspace) => "blank",
        None => "unknown",
    }
}

/// A `Scribe` return for the error line: the line's fate and key, or none.
const fn line_name(line: Option<Line>) -> &'static str {
    match line {
        None => "none",
        Some(line) => match (line.fate, line.key) {
            (Fate::Late, Key::Hash) => "late_press hash",
            (Fate::Late, Key::Backspace) => "late_press backspace",
            (Fate::Replaced(_), Key::Hash) => "replaced_press hash",
            (Fate::Replaced(_), Key::Backspace) => "replaced_press backspace",
            (Fate::Press(_), Key::Hash) => "press hash",
            (Fate::Press(_), Key::Backspace) => "press backspace",
        },
    }
}

/// Where `Arrival::on_report` landed: `ram` when its address is in `.data`.
///
/// Its `link_section` puts it there and the reset handler copies it in;
/// `.data`'s bounds are the linker script's.
fn arrival_placement() -> &'static str {
    unsafe extern "C" {
        /// The first byte of `.data` in RAM.
        static __sdata: u8;
        /// One past the last byte of `.data` in RAM.
        static __edata: u8;
    }
    // Only the addresses are taken, which needs no `unsafe`
    let start = (&raw const __sdata).addr();
    let end = (&raw const __edata).addr();
    let handler = (Arrival::on_report as *const ()).addr();
    if (start..end).contains(&handler) {
        "ram"
    } else {
        "flash"
    }
}
