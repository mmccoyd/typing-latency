//! The LED path: from a HID report's arrival to the pin.
//!
//! The units and shared data, per `docs/10_internals/code_layout.md`. This
//! module holds the path's statics and the struct that owns its peripherals;
//! each unit has a module of its own below.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

pub mod arrival;
pub mod boot_check;
pub mod scribe;
pub mod slice;
pub mod wrap;

use core::sync::atomic::AtomicU32;

use embassy_rp::Peri;
use embassy_rp::pac;
use embassy_rp::peripherals::{DMA_CH0, DMA_CH1, PIN_7, PWM_SLICE3, PWM_SLICE4};
use embassy_sync::blocking_mutex::raw::CriticalSectionRawMutex;
use embassy_sync::channel::Channel;
use tlt_fake_core::{Key, Keypress, Micros};

// Shared data on the LED path.
// Statics nothing reads yet are allowed dead until their units land.

/// The wrap stamp, Now's tick time: `TIMERAWL` at the latest wrap.
///
/// Written by Wrap's stamp channel, read by Arrival and Scribe.
#[expect(dead_code)]
pub static WRAP_STAMP: AtomicU32 = AtomicU32::new(0);

/// The held word, After's plan.
///
/// The compare word Wrap's copy channel moves into the register at each wrap.
/// Written by Arrival and the detach path; a stale value repeats Now's level.
/// Starts at rest, `BLANK`, as a detach leaves it.
#[expect(dead_code)]
pub static HELD_WORD: AtomicU32 = AtomicU32::new(slice::cc_word(Key::RESTING.lights_led()));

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
/// `LedSlice::new` and `Wrap::new` consume them.
#[expect(dead_code)] // consumed once those constructors have bodies
pub struct LedPath {
    pub led_slice: Peri<'static, PWM_SLICE3>,
    pub twin_slice: Peri<'static, PWM_SLICE4>,
    pub led_pin: Peri<'static, PIN_7>,
    pub copy_ch: Peri<'static, DMA_CH0>,
    pub stamp_ch: Peri<'static, DMA_CH1>,
}

/// The time now: `TIMERAWL`, the timer's low word.
///
/// It has no side effect, and is also the arrival stamp's source.
#[expect(dead_code)]
pub fn now() -> Micros {
    Micros::new(pac::TIMER.timerawl().read())
}
