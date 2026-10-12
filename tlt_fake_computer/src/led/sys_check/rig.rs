//! The rig the checks are run with.
//!
//! The running slices and the cycle counter, built once; its methods are:
//!
//! -   the timer waits to a counter phase or past a wrap,
//! -   a synthetic press planned as Arrival would,
//! -   and the timed spins that run from RAM.
//!
//! Nothing here is a check; each method is a step several checks take.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use core::sync::atomic::{Ordering, compiler_fence};

use cortex_m::peripheral::DWT;
use defmt::Format;
use embassy_time::Timer;
use tlt_fake_core::led::tick::wrapped_between;
use tlt_fake_core::{Key, Keypress, Micros32, Span32, UsbReport};

use super::INTERVAL;
use crate::led::arrival::Arrival;
use crate::led::clock;
use crate::led::pwm_slices::PwmSlices;
use crate::led::wrap::WRAP_STAMP;

/// How long the timer waits past a counter target, covering its wake.
pub(super) const SETTLE: Span32 = Span32::from_us(100);

/// Passes check 3 spins for the copy before giving up: hundreds of
/// microseconds against an expectation of under one.
const COPY_SPIN_PASSES: u32 = 10_000;

/// Passes check 4 spins for the pin to flip: past a whole interval at a few
/// cycles a pass.
const FLIP_SPIN_PASSES: u32 = 4_000_000;

/// What the checks are run against: the running slices and the cycle
/// counter as the check found it.
pub(super) struct Rig<'a> {
    /// The running slices.
    slices: &'a PwmSlices,
    /// The M33's cycle counter, started by `new`.
    cycles: CycleCounter,
}

/// A span in M33 cycles, or none where the chip has no cycle counter.
#[derive(Clone, Copy, Format)]
pub(super) enum Cycles {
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

impl<'a> Rig<'a> {
    /// Takes the running slices and starts the cycle counter.
    ///
    /// The counter is started here, so check 3 has it before anything is
    /// timed.
    pub(super) fn new(slices: &'a PwmSlices) -> Self {
        Self {
            slices,
            cycles: CycleCounter::start(),
        }
    }

    /// The running slices, for the checks' reads that no method here wraps.
    pub(super) const fn slices(&self) -> &'a PwmSlices {
        self.slices
    }

    /// Makes a synthetic press at a counter phase, planned as Arrival would.
    ///
    /// The arrival is now, so Scribe can widen it; the frame is 0, since USB
    /// hasn't started; the report is the key as the tester sends it.
    pub(super) async fn press_at_phase(&self, phase: Span32, key: Key) -> Keypress {
        self.until_phase(phase).await;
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
    pub(super) async fn until_phase(&self, phase: Span32) {
        let counter = self.slices.led_counter();
        let to_phase = if counter < phase {
            phase.minus(counter)
        } else {
            INTERVAL.plus(phase).minus(counter)
        };
        Timer::after(clock::duration(to_phase.plus(SETTLE))).await;
    }

    /// Waits on the timer until just past the next wrap, returning the stamp.
    ///
    /// Not a wait on the stamp itself, so a stamp that doesn't move shows in
    /// check 1 rather than hanging the check.
    pub(super) async fn after_next_wrap(&self) -> Micros32 {
        // The counter runs to TOP, the interval less one, so it's under the interval
        let remaining = INTERVAL.minus(self.slices.led_counter());
        Timer::after(clock::duration(remaining.plus(SETTLE))).await;
        WRAP_STAMP.load()
    }

    /// Cycles from the wrap until the register holds a key's word.
    ///
    /// Spins for the wrap from a settled counter read, the counter dropping,
    /// then times the spin on the register. Runs from RAM, like Arrival's
    /// handler, so a flash fetch isn't in the count; the fences keep the reads
    /// inside the two counter reads.
    /// A copy that never lands counts the spin's bound.
    #[inline(never)]
    #[unsafe(link_section = ".data.ram_func")]
    pub(super) fn cycles_until_copy(&self, key: Key) -> Cycles {
        let before = Arrival::settled_counter();
        while !wrapped_between(before, PwmSlices::counter()) {}

        compiler_fence(Ordering::SeqCst);
        let start = DWT::cycle_count();
        let mut passes: u32 = 0;
        while !self.slices.next_is(key) && passes < COPY_SPIN_PASSES {
            passes = passes.wrapping_add(1);
        }
        let end = DWT::cycle_count();
        compiler_fence(Ordering::SeqCst);

        self.cycles.span(start, end)
    }

    /// The LED counter when the pin's level changes.
    ///
    /// Runs from RAM, so the counter read follows the flip by a pass and not a
    /// flash fetch. A pin that never flips returns the counter at the bound.
    #[inline(never)]
    #[unsafe(link_section = ".data.ram_func")]
    pub(super) fn counter_at_pin_flip(&self) -> u16 {
        let before = self.slices.pin_is_high();
        let mut passes: u32 = 0;
        while self.slices.pin_is_high() == before && passes < FLIP_SPIN_PASSES {
            passes = passes.wrapping_add(1);
        }
        PwmSlices::counter()
    }

    /// The key whose word the compare register holds, if it's either's.
    pub(super) fn register_key(&self) -> Option<Key> {
        [Key::Hash, Key::Backspace]
            .into_iter()
            .find(|&key| self.slices.next_is(key))
    }
}

impl CycleCounter {
    /// Enables the counter, if the chip has one.
    ///
    /// Trace is off after a power-on reset with no debugger attached, and the
    /// counter may ignore its enable without it, so both are set here.
    ///
    /// # Panics
    ///
    /// When something took the core peripherals before the check.
    fn start() -> Self {
        if !DWT::has_cycle_counter() {
            return Self::Absent;
        }
        // Embassy leaves the core peripherals untaken on the RP2350
        let mut core = defmt::unwrap!(
            cortex_m::Peripherals::take(),
            "the core peripherals are free until the check takes them"
        );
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
