//! Two PWM slices wrapping the tick: one drives the LED, each paces a DMA.
//!
//! The LED slice drives the pin; the timestamp slice wraps with it.
//!
//! It provides interfaces for three clients:
//!
//! -   Thread mode [`PwmSlices`]:
//!     -   Constructor: [`PwmSlices::new`]
//!     -   Wrap's channel setup: `compare_register()`, and the wrap DREQ
//!         constants
//!     -   System check read-only: `led_counter()`, `stamp_counter()`,
//!         `next_is()`
//!     -   Debugging press log read-only: `pin_is_high()`
//! -   Interrupt handler and system check [`PwmSlices`]:
//!     -   [`PwmSlices::counter`] read-only.
//!     -   [`PwmSlices::commit`] write.
//! -   Public handle: [`LedRest::rest()`] to set the LED to [`Key::RESTING`].

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use embassy_rp::Peri;
use embassy_rp::gpio::Pin;
use embassy_rp::pac;
use embassy_rp::pac::dma::vals::TreqSel;
use embassy_rp::peripherals::{PIN_15, PWM_SLICE4, PWM_SLICE7};
use embassy_rp::pwm::{Config, Pwm, PwmBatch, Slice};
use fixed::FixedU16;
use fixed::types::extra::U4;
use tlt_fake_core::{Key, Plan, params};

use super::clock;
use super::wrap::HELD_WORD;

/// The LED pin: GP15, the external LED.
///
/// `PwmSlices::new` checks it against the pin it's handed.
const LED_PIN: usize = 15;

/// The LED slice: slice 7, whose channel B is GP15.
///
/// Arrival has no `PwmSlices` to ask, so it addresses the slice by this number;
/// `PwmSlices::new` checks it against the slice it's handed.
const LED_SLICE: usize = 7;

/// The timestamp slice: wraps in step with the LED slice.
///
/// It paces the stamp channel, since one DREQ can't pace two channels.
/// It drives no pin: GP8 and GP9, its channels' pins, stay free.
/// `PwmSlices::new` checks it against the slice it's handed.
const STAMP_SLICE: usize = 4;

/// The LED slice's wrap DREQ: paces the plan channel.
pub(super) const LED_WRAP_DREQ: TreqSel = TreqSel::PwmWrap7;

/// The timestamp slice's wrap DREQ: paces the stamp channel.
pub(super) const STAMP_WRAP_DREQ: TreqSel = TreqSel::PwmWrap4;

// Assert each wrap DREQ is its slice's number up from `PwmWrap0`
const _: () = assert!(
    LED_WRAP_DREQ.to_bits() as usize == TreqSel::PwmWrap0.to_bits() as usize + LED_SLICE,
    "LED_WRAP_DREQ names LED_SLICE"
);
const _: () = assert!(
    STAMP_WRAP_DREQ.to_bits() as usize == TreqSel::PwmWrap0.to_bits() as usize + STAMP_SLICE,
    "STAMP_WRAP_DREQ names STAMP_SLICE"
);

/// The slice divider: 150, for a 1 MHz count.
///
/// From the RP2350's 150 MHz system clock.
pub(super) const DIVIDER: u8 = 150;

/// The slice TOP: the interval minus one, so one wrap per refresh interval.
///
/// The parameter and the register share a width.
pub(super) const TOP: u16 = params::LED_REFRESH_INTERVAL.us() - 1;

/// The two PWM slices, the LED slice on GP15 and the timestamp slice.
///
/// Configured alike, counters aligned to the clock, enabled in one write.
///
/// - Thread-mode code reaches the slices through the thread-side `impl`.
/// - Arrival, a handler with no `self`, uses the handler-side `impl`.
///
/// The [`Pwm`] drivers are held for ownership, not access.
/// Beyond the thread-side counter reads, the registers are reached by number
/// through [`pac::PWM`].
pub(crate) struct PwmSlices {
    /// The LED slice's driver: held, since dropping it stops the slice
    /// and releases the pin.
    #[cfg_attr(
        not(debug_assertions),
        expect(
            dead_code,
            reason = "read through led_counter by the system check, a debug build's"
        )
    )]
    led: Pwm<'static>,
    /// The timestamp slice's driver: held, since dropping it stops the slice.
    #[cfg_attr(
        not(debug_assertions),
        expect(
            dead_code,
            reason = "read through stamp_counter by the system check, a debug build's"
        )
    )]
    stamp: Pwm<'static>,
}

/// Compare register word creation helpers.
impl PwmSlices {
    /// Creates a slice compare register word to set the LED lit or not.
    ///
    /// The slice's counter-compare register, CC, is one word: channel A in
    /// the low half, B in the high half.
    /// The LED is on B, from [`Self::cc_b`]; A stays 0 throughout.
    /// The word stays inside the LED path; everything outside it speaks in
    /// `Key`s.
    #[inline(always)]
    pub(super) const fn cc_word(lit: bool) -> u32 {
        (Self::cc_b(lit) as u32) << 16
    }

    /// Creates the LED channel's compare value for a lit or unlit LED.
    ///
    /// 0 for off, TOP plus 1 for on: the two values a channel holds without a
    /// pulse. The value is the driver `Config`'s `compare_b` at init, and the
    /// high half of [`Self::cc_word`] after.
    #[inline(always)]
    const fn cc_b(lit: bool) -> u16 {
        if lit { TOP + 1 } else { 0 }
    }
}

/// The thread-side interface.
impl PwmSlices {
    /// Construct, configuring both slices and starting them together.
    ///
    /// The LED shows `BLANK` from the start, and the first wrap lands on a
    /// multiple of the interval from the clock's zero.
    pub(super) fn new(
        led_slice: Peri<'static, PWM_SLICE7>,
        stamp_slice: Peri<'static, PWM_SLICE4>,
        led_pin: Peri<'static, PIN_15>,
    ) -> Self {
        // Configure both slices stopped, at rest, then align their counters to
        // the clock and enable them in one write, so they wrap in step.

        // The handler side addresses the hardware by number,
        // so the numbers have to be those of the peripherals taken here
        defmt::assert_eq!(led_slice.number(), LED_SLICE);
        defmt::assert_eq!(stamp_slice.number(), STAMP_SLICE);
        defmt::assert_eq!(usize::from(led_pin.pin()), LED_PIN);

        // One configuration for both: a microsecond count, one wrap per
        // interval, and the compare at rest.
        // The register is seeded here so boot shows `BLANK`
        // on either background;
        // the default of 0 is `CHAR` on a light one.
        // Enable stays off until both counters are written.
        let mut config = Config::default();
        config.divider = FixedU16::<U4>::from_num(DIVIDER);
        config.top = TOP;
        config.compare_b = Self::cc_b(Key::RESTING.lights_led());
        config.enable = false;

        // The drivers write the configuration and take the pin for PWM
        let led = Pwm::new_output_b(led_slice, led_pin, config.clone());
        let stamp = Pwm::new_free(stamp_slice, config);

        // Enable input read on the LED pin, for debug printing its state.
        // The driver enables the pad's input only for a count input, so the
        // level `pin_is_high` reads back needs it set here.
        // Erratum E9's leakage doesn't apply here as it
        // needs the output buffer off, and the slice drives this pad.
        pac::PADS_BANK0.gpio(LED_PIN).modify(|w| w.set_ie(true));

        // Both counters at 0, enabled as the clock reaches a multiple of the
        // interval, so the wraps land on the multiples.
        // The spin is at most one interval, before anything else runs.
        // The enable lands within the multiple's microsecond: the spin's
        // exit and one write, which the system check measures as the
        // offset.
        led.set_counter(0);
        stamp.set_counter(0);
        while !clock::now()
            .raw()
            .is_multiple_of(u32::from(params::LED_REFRESH_INTERVAL.us()))
        {}

        // One `EN` write starts both in the same cycle
        PwmBatch::set_enabled(true, |batch| {
            batch.enable(&led);
            batch.enable(&stamp);
        });

        Self { led, stamp }
    }

    /// Returns the LED slice counter microseconds into the current period.
    #[cfg_attr(
        not(debug_assertions),
        expect(dead_code, reason = "the system check, a debug build's, is its caller")
    )]
    pub(super) fn led_counter(&self) -> u16 {
        self.led.counter()
    }

    /// Returns the timestamp slice counter microseconds into the current period.
    ///
    /// That it matches the LED slice counter is checked in the system check.
    #[cfg_attr(
        not(debug_assertions),
        expect(dead_code, reason = "the system check, a debug build's, is its caller")
    )]
    pub(super) fn stamp_counter(&self) -> u16 {
        self.stamp.counter()
    }

    /// The LED slice's compare register address: the plan channel's target.
    #[expect(
        clippy::unused_self,
        reason = "the &self is proof the slices run; \
                  the address goes by number, as the handler side does"
    )]
    pub(super) const fn compare_register(&self) -> *mut u32 {
        pac::PWM.ch(LED_SLICE).cc().as_ptr().cast()
    }

    /// Whether the compare register holds this key's level: Next's plan.
    ///
    /// The system check polls it to time the copy gap, from RAM, so it
    /// inlines.
    #[cfg_attr(
        not(debug_assertions),
        expect(dead_code, reason = "the system check, a debug build's, is its caller")
    )]
    #[expect(
        clippy::unused_self,
        reason = "the &self is proof the slices run; \
                  the read goes by number, as the handler side does"
    )]
    #[inline(always)]
    pub(super) fn next_is(&self, key: Key) -> bool {
        pac::PWM.ch(LED_SLICE).cc().read().0 == Self::cc_word(key.lights_led())
    }

    /// Whether the LED pin is high: the pad read back.
    ///
    /// Through the GPIO input register, for `debug_press` and the system
    /// check's spin on the flip, from RAM, so it inlines.
    #[expect(
        clippy::unused_self,
        reason = "the &self is proof the slices run; \
                  the read goes by number, as the handler side does"
    )]
    #[inline(always)]
    pub(super) fn pin_is_high(&self) -> bool {
        pac::IO_BANK0.gpio(LED_PIN).status().read().infrompad()
    }
}

/// The handler-side interface for Arrival, which has no `self`.
///
/// Its writes can't go through the [`Pwm`] driver: the driver writes through
/// `&mut self`, which a handler can't hold without a lock, and its
/// `set_duty_cycle` read-modify-writes both channels, where the compare
/// register needs one whole-word store.
///
/// `LedPath::start` builds the `PwmSlices` before the USB interrupt can fire,
/// so the slices are running whenever Arrival calls these.
///
/// `LedRest` shares `write_from_next`, from thread mode, and the system check
/// calls `commit`, as the real write path.
impl PwmSlices {
    /// Returns the slice counter, as Arrival reads it around its decision.
    #[inline(always)]
    pub(super) fn counter() -> u16 {
        pac::PWM.ch(LED_SLICE).ctr().read().ctr()
    }

    /// Carries out a plan for a key, writing the register and held word as
    /// needed.
    #[inline(always)]
    pub(super) fn commit(plan: Plan, key: Key) {
        match plan {
            // The coming tick: the register, and the held word so After repeats it
            Plan::Next(_) => Self::write_from_next(key),
            // The tick after: the copy at the next wrap carries it to the register
            Plan::After(_) => HELD_WORD.store(key),
            // Already past: nothing to write, Scribe logs it
            Plan::Late => {}
        }
    }

    /// The write that takes effect from the Next tick on: both words.
    ///
    /// The register covers the Next tick alone, since the copy overwrites it
    /// at each wrap; the held word covers After and every tick past it.
    /// The held word goes first, so a wrap between the two copies the new word
    /// over the register rather than the old one.
    #[inline(always)]
    fn write_from_next(key: Key) {
        HELD_WORD.store(key);
        Self::write_compare(Self::cc_word(key.lights_led()));
    }

    /// Writes the LED slice compare register as a whole word.
    ///
    /// It lands at the wrap.
    #[inline(always)]
    fn write_compare(word: u32) {
        pac::PWM
            .ch(LED_SLICE)
            .cc()
            .write_value(pac::pwm::regs::ChCc(word));
    }
}

/// Handle for the USB task to rest the LED if the tester is lost.
///
/// The one thing outside `led` that can touch the slice, and the only thing
/// it can do with it. Zero-size: the write goes by number, as the handler side
/// does, and the handle is proof the slices run, since only `start` makes one.
#[derive(Clone, Copy)]
pub(crate) struct LedRest(());

impl LedRest {
    /// A handle, from the running slices.
    pub(super) const fn new(_slices: &PwmSlices) -> Self {
        Self(())
    }

    /// Puts the LED at rest: `BLANK` from the Next tick on.
    ///
    /// Writes both words: the register for the Next tick, and the held word,
    /// which the copy repeats at After and every tick past it.
    /// The detach path, so a press in flight when the tester leaves can't
    /// leave the LED lit.
    #[expect(dead_code, reason = "the host bus task calls it on detach, phase 2")]
    #[expect(
        clippy::unused_self,
        reason = "the handle is proof the slices run; the write goes by number, as the handler side does"
    )]
    pub(crate) fn rest(self) {
        PwmSlices::write_from_next(Key::RESTING);
    }
}
