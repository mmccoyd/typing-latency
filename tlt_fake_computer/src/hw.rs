//! The LED path's hardware: which slices, pin, DMA channels, and USB
//! slot it uses, and the register reads and writes its units make.
//!
//! Each accessor is one row of `docs/10_internals/rust_shared_data.md`,
//! written against the PAC so `cargo check` holds the register and
//! field names before any unit calls them.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// Declared ahead of the units that use them; drop once Wrap, Arrival,
// and the boot check land in phase 1's second half.
#![allow(dead_code)]

use embassy_rp::Peri;
use embassy_rp::pac;
use embassy_rp::peripherals::{DMA_CH0, DMA_CH1, PIN_7, PWM_SLICE3, PWM_SLICE4};
use tlt_fake_core::params::{self, Background};

/// The LED pin: GP7, the external LED.
pub const LED_PIN: usize = 7;

/// The LED slice: slice 3, whose channel B is GP7.
pub const LED_SLICE: usize = 3;

/// The twin slice: wraps in step with the LED slice and paces the stamp
/// channel, since one DREQ can't pace two channels.
/// Its pins, GP8 and GP9, aren't brought out on the Tiny 2040.
pub const TWIN_SLICE: usize = 4;

/// The copy channel: DMA channel 0, moving the held word into the
/// compare register at each wrap.
pub const COPY_CH: usize = 0;

/// The stamp channel: DMA channel 1, moving `TIMERAWL` into the wrap
/// stamp at each wrap.
pub const STAMP_CH: usize = 1;

/// The HID interrupt slot: 1, since the HID pipe is the only interrupt
/// pipe the fake opens and the driver hands out the lowest free slot.
pub const HID_INT_EP: usize = 1;

/// The HID slot's bits in `BUFF_STATUS`: the pair for slot 1.
pub const HID_BUFF_STATUS_MASK: u32 = 0b11 << (HID_INT_EP * 2);

/// The slice divider: 125, so the counter runs at 1 MHz from the
/// 125 MHz system clock.
pub const PWM_DIVIDER: u8 = 125;

/// The slice TOP: the interval minus one, so one wrap per refresh
/// interval. The parameter's range check keeps it in 16 bits.
pub const PWM_TOP: u16 = (params::LED_REFRESH_INTERVAL_US - 1) as u16;

/// The compare word for off: channel B at 0, in the register's high
/// half; channel A, the low half, stays 0 throughout.
pub const CC_OFF: u32 = 0;

/// The compare word for on: channel B at TOP plus 1, glitch-free.
pub const CC_ON: u32 = (PWM_TOP as u32 + 1) << 16;

/// The compare word for `BLANK`: off on a dark background, on on a
/// light one.
pub const CC_BLANK: u32 = match params::LED_BACKGROUND {
    Background::Dark => CC_OFF,
    Background::Light => CC_ON,
};

/// The compare word for `CHAR`: the opposite of `BLANK`.
pub const CC_CHAR: u32 = match params::LED_BACKGROUND {
    Background::Dark => CC_ON,
    Background::Light => CC_OFF,
};

/// The LED path's peripherals: taken at boot so nothing else can.
pub struct LedPath {
    pub led_slice: Peri<'static, PWM_SLICE3>,
    pub twin_slice: Peri<'static, PWM_SLICE4>,
    pub led_pin: Peri<'static, PIN_7>,
    pub copy_ch: Peri<'static, DMA_CH0>,
    pub stamp_ch: Peri<'static, DMA_CH1>,
}

// Register accessors, one per shared hardware item.
impl LedPath {
    /// The arrival stamp's source: `TIMERAWL`, the timer's low word
    /// with no side effect.
    pub fn timerawl() -> u32 {
        pac::TIMER.timerawl().read()
    }

    /// The slice counter: microseconds into the current period.
    pub fn slice_counter() -> u16 {
        pac::PWM.ch(LED_SLICE).ctr().read().ctr()
    }

    /// The twin's counter: compared with the LED slice's by the boot
    /// check.
    pub fn twin_counter() -> u16 {
        pac::PWM.ch(TWIN_SLICE).ctr().read().ctr()
    }

    /// The compare register write: Next's plan as a whole word, which
    /// lands at the wrap.
    pub fn write_compare(word: u32) {
        pac::PWM
            .ch(LED_SLICE)
            .cc()
            .write_value(pac::pwm::regs::ChCc(word));
    }

    /// The compare register read: the word as last written, which the
    /// boot check polls to time the copy gap.
    pub fn read_compare() -> u32 {
        pac::PWM.ch(LED_SLICE).cc().read().0
    }

    /// The HID slot's `BUFF_STATUS` bits: set while a report sits in
    /// its buffer.
    pub fn hid_report_ready() -> bool {
        pac::USB.buff_status().read().0 & HID_BUFF_STATUS_MASK != 0
    }

    /// The HID buffer address: the DPRAM offset the driver programmed
    /// into the slot's control word.
    /// Interrupt endpoint `n` is control word `n - 1`, as EP0 has none.
    pub fn hid_buffer_address() -> u16 {
        pac::USB_DPRAM
            .ep_in_control(HID_INT_EP - 1)
            .read()
            .buffer_address()
    }

    /// The LED pin level: the pad read back through the GPIO input
    /// register, for `press_debug`.
    pub fn led_pin_level() -> bool {
        pac::IO_BANK0.gpio(LED_PIN).status().read().infrompad()
    }
}
