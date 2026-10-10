//! Two PWM slices wrapping the tick: one drives the LED, each paces a DMA.
//!
//! The LED slice drives the pin; the timestamp slice wraps with it.
//!
//! It provides interfaces for three clients:
//!
//! -   Thread mode [`PwmSlices`]:
//!     -   Constructor: [`PwmSlices::new`]
//!     -   System check read-only: `led_counter()`, `stamp_counter()`,
//!         `next_is()`
//!     -   Debugging press log read-only: `pin_is_high()`
//! -   Interrupt handler and system check [`PwmSlices`]:
//!     -   [`PwmSlices::counter`] read-only.
//!     -   [`PwmSlices::commit`] write.
//! -   Public handle: [`LedRest::rest()`] to set the LED to [`Key::RESTING`].

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// Declared ahead of the units that use them.
#![expect(
    dead_code,
    reason = "LedPath::start constructs it; \
              Wrap, Arrival, and the system check use it"
)]

use embassy_rp::Peri;
use embassy_rp::gpio::Pin;
use embassy_rp::pac;
use embassy_rp::peripherals::{PIN_15, PWM_SLICE4, PWM_SLICE7};
use embassy_rp::pwm::{Pwm, Slice};
use tlt_fake_core::{Key, Plan, params};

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

/// The slice divider: 150, for a 1 MHz count.
///
/// From the RP2350's 150 MHz system clock.
pub(super) const DIVIDER: u8 = 150;

/// The slice TOP: the interval minus one, so one wrap per refresh interval.
///
/// The parameter and the register share a width.
pub(super) const TOP: u16 = params::LED_REFRESH_INTERVAL.us() - 1;

/// Creates a slice compare register word to set the LED lit or not.
///
/// The slice's counter-compare register, CC, is one word: channel A in the low
/// half, B in the high half. The LED is on B: 0 for off, TOP plus 1 for on.
/// A stays 0 throughout.
/// The word stays inside the LED path; everything outside it speaks in `Key`s.
#[expect(
    clippy::arithmetic_side_effects,
    reason = "TOP is at most the interval's upper bound, 19_999"
)]
#[inline(always)]
pub(super) const fn cc_word(lit: bool) -> u32 {
    if lit { (TOP as u32 + 1) << 16 } else { 0 }
}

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
    led: Pwm<'static>,
    /// The timestamp slice's driver: held, since dropping it stops the slice.
    stamp: Pwm<'static>,
}

/// The thread-side interface.
impl PwmSlices {
    /// Construct, configuring both slices and starting them together.
    #[expect(
        clippy::needless_pass_by_value,
        reason = "the body moves them into the drivers, phase 1"
    )]
    pub(super) fn new(
        led_slice: Peri<'static, PWM_SLICE7>,
        stamp_slice: Peri<'static, PWM_SLICE4>,
        led_pin: Peri<'static, PIN_15>,
    ) -> Self {
        // The handler side addresses the hardware by number,
        // so the numbers have to be those of the peripherals taken here
        defmt::assert_eq!(led_slice.number(), LED_SLICE);
        defmt::assert_eq!(stamp_slice.number(), STAMP_SLICE);
        defmt::assert_eq!(usize::from(led_pin.pin()), LED_PIN);

        // TODO: seed the compare register with `Key::RESTING`'s word through
        // the driver's `Config`; the default of 0 is `CHAR` on a light
        // background, shown until the first wrap copies the held word in.
        // TODO: enable the LED pad's input, off at reset and left off by the
        // driver for an output, so `pin_is_high` can read the level back.
        todo!("slice configuration and synchronous start, phase 1 second half")
    }

    /// Returns the LED slice counter microseconds into the current period.
    pub(super) fn led_counter(&self) -> u16 {
        self.led.counter()
    }

    /// Returns the timestamp slice counter microseconds into the current period.
    ///
    /// That it matches the LED slice counter is checked in the system check.
    pub(super) fn stamp_counter(&self) -> u16 {
        self.stamp.counter()
    }

    /// Whether the compare register holds this key's level: Next's plan.
    ///
    /// The system check polls it to time the copy gap.
    #[expect(
        clippy::unused_self,
        reason = "the &self is proof the slices run; \
                  the read goes by number, as the handler side does"
    )]
    pub(super) fn next_is(&self, key: Key) -> bool {
        pac::PWM.ch(LED_SLICE).cc().read().0 == cc_word(key.lights_led())
    }

    /// Whether the LED pin is high: the pad read back.
    ///
    /// Through the GPIO input register, for `debug_press`.
    #[expect(
        clippy::unused_self,
        reason = "the &self is proof the slices run; \
                  the read goes by number, as the handler side does"
    )]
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
/// `LedRest` shares `write_from_next`, from thread mode.
// TODO: the system check calls `commit` too, as the real write path.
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
        Self::write_compare(cc_word(key.lights_led()));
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
    #[expect(
        clippy::unused_self,
        reason = "the handle is proof the slices run; the write goes by number, as the handler side does"
    )]
    pub(crate) fn rest(self) {
        PwmSlices::write_from_next(Key::RESTING);
    }
}
