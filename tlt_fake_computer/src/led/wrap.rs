//! Two DMA channels moving After to Next and clock to timestamp each tick.
//!
//! The copy of the held word into the compare register, and the stamp of
//! `TIMERAWL` into the wrap stamp.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use core::sync::atomic::{AtomicU32, Ordering, compiler_fence};

use embassy_rp::Peri;
use embassy_rp::dma::{Channel, ChannelInstance};
use embassy_rp::mode::Blocking;
use embassy_rp::pac;
use embassy_rp::pac::dma::vals::{DataSize, TransCountMode, TreqSel};
use tlt_fake_core::{Key, Micros32};

use super::pwm_slices::{LED_WRAP_DREQ, PwmSlices, STAMP_WRAP_DREQ};

/// The Current interval's start time: `TIMERAWL` at the latest wrap.
///
/// Written by Wrap's stamp channel, read by Arrival and Scribe.
pub(super) static WRAP_STAMP: WrapStamp = WrapStamp::new();

/// The held word, After's plan.
///
/// The compare word Wrap's plan channel moves into the register at each wrap.
/// Written by Arrival and the detach path;
/// a stale value repeats Current's level.
/// Starts at rest, `BLANK`, as a detach leaves it.
pub(super) static HELD_WORD: HeldWord = HeldWord::new();

/// The two channels, set up once.
///
/// Fixed addresses, endless mode, and their interrupts off.
pub(crate) struct Wrap {
    /// The plan channel: the held word into the compare register,
    /// paced by the LED slice's wrap DREQ.
    #[expect(
        dead_code,
        reason = "held so the channel stays owned; the hardware runs it"
    )]
    plan: Channel<'static, Blocking>,
    /// The stamp channel: `TIMERAWL` into the wrap stamp,
    /// paced by the timestamp slice's wrap DREQ.
    #[expect(
        dead_code,
        reason = "held so the channel stays owned; the hardware runs it"
    )]
    stamp: Channel<'static, Blocking>,
}

impl Wrap {
    /// Arms both channels on their slices' wrap DREQs.
    ///
    /// Any two free channels do; each driver carries its own number.
    /// Takes the running slices as proof there are wraps to pace by.
    pub(super) fn new(
        plan: Peri<'static, impl ChannelInstance>,
        stamp: Peri<'static, impl ChannelInstance>,
        slices: &PwmSlices,
    ) -> Self {
        // Arm each channel once on its slice's wrap DREQ, with fixed addresses
        // and no end, so it runs for the program with no code at the wrap.

        // No interrupt: nothing waits on a transfer, and the handler would
        // be code at the wrap
        let plan = Channel::new_no_interrupt(plan);
        let stamp = Channel::new_no_interrupt(stamp);

        // The copy: the held word into the compare register
        Move {
            from: HELD_WORD.dma_source(),
            to: slices.compare_register(),
            dreq: LED_WRAP_DREQ,
        }
        .arm(&plan);
        // The stamp: the timer's low word, read with no side effect, into
        // the wrap stamp
        Move {
            from: pac::TIMER0.timerawl().as_ptr().cast_const(),
            to: WRAP_STAMP.dma_target(),
            dreq: STAMP_WRAP_DREQ,
        }
        .arm(&stamp);

        Self { plan, stamp }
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

/// One channel's job: a word from a source to a target, at each pulse of a
/// DREQ.
#[derive(Clone, Copy)]
struct Move {
    /// The word read, at a fixed address.
    from: *const u32,
    /// Where it's written, at a fixed address.
    to: *mut u32,
    /// The request that paces it, one transfer per pulse.
    dreq: TreqSel,
}

impl Move {
    /// Arms a channel with this job, endlessly.
    ///
    /// The register order is the driver's own, which `configure` in
    /// `embassy-rp`'s `dma.rs` sets out: addresses and count, a fence, then
    /// the control word, whose write is the trigger.
    #[expect(
        clippy::cast_possible_truncation,
        reason = "the RP2350's address space is 32 bits"
    )]
    fn arm(self, ch: &Channel<'static, Blocking>) {
        let regs = ch.regs();
        regs.read_addr().write_value(self.from.addr() as u32);
        regs.write_addr().write_value(self.to.addr() as u32);
        // Endless mode never decrements the count, so the channel never
        // halts; the count is set to one transfer, the shape of each pulse
        regs.trans_count().write(|w| {
            w.set_mode(TransCountMode::Endless);
            w.set_count(1);
        });

        // The addresses are in place before the trigger
        compiler_fence(Ordering::SeqCst);

        // The trigger starts the channel, which then waits for its DREQ.
        // A chain to itself is no chain; quiet, so a transfer sets no flag.
        regs.ctrl_trig().write(|w| {
            w.set_treq_sel(self.dreq);
            w.set_data_size(DataSize::SizeWord);
            w.set_incr_read(false);
            w.set_incr_write(false);
            w.set_chain_to(ch.number());
            w.set_irq_quiet(true);
            w.set_en(true);
        });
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
        Self(AtomicU32::new(PwmSlices::cc_word(
            Key::RESTING.lights_led(),
        )))
    }

    /// Holds a key's level for the After tick.
    #[inline(always)]
    pub(super) fn store(&self, key: Key) {
        self.0
            .store(PwmSlices::cc_word(key.lights_led()), Ordering::Relaxed);
    }

    /// The address the plan channel reads from.
    const fn dma_source(&self) -> *const u32 {
        self.0.as_ptr().cast_const()
    }
}
