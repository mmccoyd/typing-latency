//! The PWM slices: the LED slice and its twin, as one owning struct.
//!
//! The LED slice drives the pin; the twin wraps with it.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// Declared ahead of the units that use them; drop once Wrap, Arrival,
// and the boot check land.
#![expect(dead_code)]

use embassy_rp::Peri;
use embassy_rp::pac;
use embassy_rp::peripherals::{PIN_7, PWM_SLICE3, PWM_SLICE4};
use embassy_rp::pwm::Pwm;
use tlt_fake_core::params;

/// The LED pin: GP7, the external LED.
pub const LED_PIN: usize = 7;

/// The LED slice: slice 3, whose channel B is GP7.
pub const LED_SLICE: usize = 3;

/// The twin slice: wraps in step with the LED slice.
///
/// It paces the stamp channel, since one DREQ can't pace two channels. Its
/// pins, GP8 and GP9, aren't brought out on the Tiny 2040.
pub const TWIN_SLICE: usize = 4;

/// The slice divider: 125, for a 1 MHz count.
///
/// From the 125 MHz system clock.
pub const DIVIDER: u8 = 125;

/// The slice TOP: the interval minus one, so one wrap per refresh interval.
///
/// The parameter's range check keeps it in 16 bits.
pub const TOP: u16 = (params::LED_REFRESH_INTERVAL.us() - 1) as u16;

/// The compare word that lights the LED, or doesn't.
///
/// CC is the datasheet's name for the slice's counter-compare register, one
/// word holding channel A in the low half and B in the high half. The LED is
/// on B: 0 for off, TOP plus 1 for on, both glitch-free. A stays 0 throughout.
pub const fn cc_word(lit: bool) -> u32 {
    if lit { (TOP as u32 + 1) << 16 } else { 0 }
}

/// The two slices: the LED slice on GP7 and its twin.
///
/// Configured alike, counters aligned to the clock, enabled in one write.
pub struct LedSlice {
    led: Pwm<'static>,
    twin: Pwm<'static>,
}

impl LedSlice {
    /// Configures both slices and starts them together.
    pub fn new(
        _led_slice: Peri<'static, PWM_SLICE3>,
        _twin_slice: Peri<'static, PWM_SLICE4>,
        _led_pin: Peri<'static, PIN_7>,
    ) -> Self {
        todo!("slice configuration and synchronous start, phase 1 second half")
    }

    /// The slice counter: microseconds into the current period.
    pub fn counter() -> u16 {
        pac::PWM.ch(LED_SLICE).ctr().read().ctr()
    }

    /// The twin's counter: compared with the LED slice's by the boot check.
    pub fn twin_counter() -> u16 {
        pac::PWM.ch(TWIN_SLICE).ctr().read().ctr()
    }

    /// The compare register write: Next's plan as a whole word.
    ///
    /// It lands at the wrap.
    pub fn write_compare(word: u32) {
        pac::PWM
            .ch(LED_SLICE)
            .cc()
            .write_value(pac::pwm::regs::ChCc(word));
    }

    /// The compare register read: the word as last written.
    ///
    /// The boot check polls it to time the copy gap.
    pub fn read_compare() -> u32 {
        pac::PWM.ch(LED_SLICE).cc().read().0
    }

    /// The LED pin level: the pad read back.
    ///
    /// Through the GPIO input register, for `press_debug`.
    pub fn pin_level() -> bool {
        pac::IO_BANK0.gpio(LED_PIN).status().read().infrompad()
    }
}
