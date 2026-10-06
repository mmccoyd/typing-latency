//! The LED path: from a HID report's arrival to the pin.
//!
//! The units and shared data, per `docs/10_internals/code_layout.md`. This
//! module holds the path's statics and the struct that owns its peripherals;
//! each unit has a module of its own below.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

pub mod arrival;
#[cfg(debug_assertions)]
pub mod boot_check;
pub mod scribe;
pub mod slice;
pub mod wrap;

use embassy_rp::Peri;
use embassy_rp::pac;
use embassy_rp::peripherals::{DMA_CH0, DMA_CH1, PIN_15, PWM_SLICE4, PWM_SLICE7};
use embassy_sync::blocking_mutex::raw::CriticalSectionRawMutex;
use embassy_sync::channel::Channel;
use tlt_fake_core::{Keypress, Micros32};

use slice::LedSlice;
use wrap::Wrap;

// Shared data on the LED path.
// Statics nothing reads yet are allowed dead until their units land.

/// The wrap stamp, Now's tick time: `TIMERAWL` at the latest wrap.
///
/// Written by Wrap's stamp channel, read by Arrival and Scribe.
#[expect(
    dead_code,
    reason = "Wrap::new takes its address; Arrival and Scribe read it in phase 4"
)]
pub static WRAP_STAMP: wrap::WrapStamp = wrap::WrapStamp::new();

/// The held word, After's plan.
///
/// The compare word Wrap's copy channel moves into the register at each wrap.
/// Written by Arrival and the detach path; a stale value repeats Now's level.
/// Starts at rest, `BLANK`, as a detach leaves it.
#[expect(
    dead_code,
    reason = "Wrap::new takes its address; Arrival stores through LedSlice in phase 4"
)]
pub static HELD_WORD: wrap::HeldWord = wrap::HeldWord::new();

/// The Keypress channel: one Keypress per send by Arrival, with its USB report
///
/// Pushed by Arrival with `try_send` and awaited by Scribe.
pub static KEYPRESSES: Channel<CriticalSectionRawMutex, Keypress, KEYPRESS_DEPTH> = Channel::new();

/// The channel's depth.
///
/// Reports arrive at most once a millisecond and Scribe drains each within a
/// refresh interval, so a few slots is plenty.
pub const KEYPRESS_DEPTH: usize = 8;

/// The LED path's peripherals: taken at boot so nothing else can.
///
/// `start` consumes them.
#[expect(
    dead_code,
    reason = "main calls start once the constructors have bodies"
)]
pub struct LedPath {
    /// The LED slice: its channel B drives the LED pin.
    pub led_slice: Peri<'static, PWM_SLICE7>,
    /// The twin slice: wraps with the LED slice, to pace the stamp channel.
    pub twin_slice: Peri<'static, PWM_SLICE4>,
    /// The LED pin: GP15, handed to the LED slice as its output.
    pub led_pin: Peri<'static, PIN_15>,
    /// The copy channel: moves the held word into the compare register.
    pub copy_ch: Peri<'static, DMA_CH0>,
    /// The stamp channel: writes `TIMERAWL` into the wrap stamp.
    pub stamp_ch: Peri<'static, DMA_CH1>,
}

impl LedPath {
    /// Starts the LED path: the slices, Wrap on their wraps, the boot check.
    ///
    /// Each step takes the one before it, so they can't run out of order.
    /// The caller keeps both for the life of the program: dropping the slices
    /// stops them.
    #[expect(
        dead_code,
        reason = "main calls start once the constructors have bodies"
    )]
    pub fn start(self) -> (LedSlice, Wrap) {
        let slices = LedSlice::new(self.led_slice, self.twin_slice, self.led_pin);
        let wrap = Wrap::new(self.copy_ch, self.stamp_ch, &slices);

        // The hardware facts the design builds on, before USB can interrupt
        #[cfg(debug_assertions)]
        boot_check::run(&slices, &wrap);

        (slices, wrap)
    }
}

/// The time now: `TIMERAWL`, the timer's low word.
///
/// It has no side effect, and is also the arrival stamp's source.
#[expect(
    dead_code,
    reason = "Arrival's stamp and Scribe's just_past call it in phase 4"
)]
pub fn now() -> Micros32 {
    Micros32::new(pac::TIMER0.timerawl().read())
}
