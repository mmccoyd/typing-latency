//! Two DMA channels moving After to Next and clock to timestamp each tick.
//!
//! The copy of the held word into the compare register, and the stamp of
//! `TIMERAWL` into the wrap stamp.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// Declared ahead of the setup that uses them.
#![expect(dead_code, reason = "LedPath::start calls Wrap::new")]

use core::sync::atomic::{AtomicU32, Ordering};

use embassy_rp::Peri;
use embassy_rp::dma::{Channel, ChannelInstance};
use embassy_rp::mode::Blocking;
use tlt_fake_core::{Key, Micros32};

use super::pwm_slices::{self, PwmSlices};

/// The Current interval's start time: `TIMERAWL` at the latest wrap.
///
/// Written by Wrap's stamp channel, read by Arrival and Scribe.
#[expect(
    dead_code,
    reason = "Wrap::new takes its address; Arrival and Scribe read it in phase 4"
)]
pub(super) static WRAP_STAMP: WrapStamp = WrapStamp::new();

/// The held word, After's plan.
///
/// The compare word Wrap's plan channel moves into the register at each wrap.
/// Written by Arrival and the detach path;
/// a stale value repeats Current's level.
/// Starts at rest, `BLANK`, as a detach leaves it.
#[expect(
    dead_code,
    reason = "Wrap::new takes its address; \
    Arrival stores through PwmSlices::commit in phase 4"
)]
pub(super) static HELD_WORD: HeldWord = HeldWord::new();

/// The two channels, set up once.
///
/// Fixed addresses, endless mode, and their interrupts off.
pub(crate) struct Wrap {
    /// The plan channel: the held word into the compare register,
    /// paced by the LED slice's wrap DREQ.
    plan: Channel<'static, Blocking>,
    /// The stamp channel: `TIMERAWL` into the wrap stamp,
    /// paced by the timestamp slice's wrap DREQ.
    stamp: Channel<'static, Blocking>,
}

impl Wrap {
    /// Arms both channels on their slices' wrap DREQs.
    ///
    /// Any two free channels do; each driver carries its own number.
    /// Takes the running slices as proof there are wraps to pace by.
    pub(super) fn new(
        _plan: Peri<'static, impl ChannelInstance>,
        _stamp: Peri<'static, impl ChannelInstance>,
        _slices: &PwmSlices,
    ) -> Self {
        todo!("DMA channel setup, phase 1 second half")
    }

    /// Blocks until the first wrap has stamped, at most one interval.
    ///
    /// The stamp is zero until then, and a wrap's stamp can't be zero, since
    /// time has passed since boot. `LedPath::start` calls it before
    /// returning, so every reader of the stamp sees a real tick.
    #[expect(
        clippy::unused_self,
        reason = "the &self is proof the stamp channel is armed; \
                  the stamp is this module's static"
    )]
    pub(super) fn wait_first_wrap(&self) {
        while WRAP_STAMP.load().raw() == 0 {}
    }
}

/// The wrap stamp's cell: a time only the stamp channel writes.
///
/// One word, so the channel's write and a load are each atomic.
/// Code can only `load` it; the address to write stays in this module.
pub(super) struct WrapStamp(AtomicU32);

impl WrapStamp {
    /// A stamp of zero, the timer's value at boot.
    ///
    /// It stays zero until the first wrap lands, which `LedPath::start`
    /// waits for before returning, so no reader sees it.
    pub(super) const fn new() -> Self {
        Self(AtomicU32::new(0))
    }

    /// The time of the latest wrap.
    #[inline(always)]
    pub(super) fn load(&self) -> Micros32 {
        Micros32::new(self.0.load(Ordering::Relaxed))
    }

    /// The address the stamp channel writes to.
    const fn dma_target(&self) -> *mut u32 {
        self.0.as_ptr()
    }
}

/// The held word's cell: a compare word only the plan channel reads.
///
/// Code can only `store` to it, and stores a `Key`, so it holds one of the
/// two compare words and nothing else. The address to read stays in this
/// module.
pub(super) struct HeldWord(AtomicU32);

impl HeldWord {
    /// A held word at rest, `BLANK`, as a detach leaves it.
    pub(super) const fn new() -> Self {
        Self(AtomicU32::new(pwm_slices::cc_word(
            Key::RESTING.lights_led(),
        )))
    }

    /// Holds a key's level for the After tick.
    #[inline(always)]
    pub(super) fn store(&self, key: Key) {
        self.0
            .store(pwm_slices::cc_word(key.lights_led()), Ordering::Relaxed);
    }

    /// The address the plan channel reads from.
    const fn dma_source(&self) -> *const u32 {
        self.0.as_ptr().cast_const()
    }
}
