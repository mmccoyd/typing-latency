//! The LED path from HID report arrival to the LED pin and logging.
//!
//! No code runs to change the LED from one refresh interval to the next:
//! PWM double buffering puts the Next interval's level on the pin,
//! and DMA shifts the After interval's key into the Next interval's register
//! and stamps the Current interval's start.
//!
//! Arrival plans each new press against that stamp,
//! in a USB interrupt handler from RAM.
//! It writes the press's key to After, and to Next when it's early enough,
//! and never logs.
//!
//! Scribe logs each press after its refresh interval starts,
//! so Arrival never waits on Scribe's output.
//!
//! ```text
//!                     HID report
//!                         │
//!                         ▼
//!  clock now() ──▶     Arrival     ─▶ Keypress ch ─▶ Scribe ─▶ log
//!                     (Planner)
//!                       │   ╰──────────────────────────╮
//!                       ▼                              ▼
//!        Current       Next                           After
//!        refresh       refresh                        refresh
//!        Key           Key                            Key
//!         │             │                              │
//! LED ◀─ latched  ◀─┬─ buffered  ◀─── plan ch ◀────── held word
//! pin    compare    │  compare          DMA
//!        register   │  register          ▲
//!                   │                    │
//!         PWM LED slice ──────── DREQ ───╯
//!          ╎
//!          ╎ PWM's wrap in step at refresh interval
//!          ╎
//!         PWM timestamp slice ── DREQ ───╮
//!                                        │
//!                                        ▼
//!   Current interval's start time ◀── stamp ch ◀── TIMERAWL
//!   read by Arrival                     DMA        of clock
//!
//! ```
//!
//! Each unit has a module of its own below, per
//! `docs/10_internals/code_layout.md`.
//! A shared static lives in its writer's module,
//! or with the channel setup when DMA reads or writes it.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

mod arrival;
mod clock;
mod pwm_slices;
mod scribe;
#[cfg(debug_assertions)]
mod sys_check;
mod wrap;

pub(crate) use arrival::Arrival;
pub(crate) use pwm_slices::LedRest;
pub(crate) use scribe::scribe;

use embassy_rp::Peri;
use embassy_rp::peripherals::{DMA_CH0, DMA_CH1, PIN_15, PWM_SLICE4, PWM_SLICE7};

use pwm_slices::PwmSlices;
use wrap::Wrap;

/// The LED path's peripherals: taken at boot so nothing else can.
///
/// `start` consumes them.
#[expect(
    dead_code,
    reason = "main calls start once the constructors have bodies"
)]
pub(crate) struct LedPath {
    /// The LED slice: its channel B drives the LED pin.
    pub led_slice: Peri<'static, PWM_SLICE7>,
    /// The timestamp slice: wraps with the LED slice, to pace the stamp channel.
    pub stamp_slice: Peri<'static, PWM_SLICE4>,
    /// The LED pin: GP15, handed to the LED slice as its output.
    pub led_pin: Peri<'static, PIN_15>,
    /// The plan channel: moves the held word into the compare register.
    pub plan_ch: Peri<'static, DMA_CH0>,
    /// The stamp channel: writes `TIMERAWL` into the wrap stamp.
    pub stamp_ch: Peri<'static, DMA_CH1>,
}

impl LedPath {
    /// Starts the LED path: the slices, Wrap on their wraps, the first wrap,
    /// the system check.
    ///
    /// Each step takes the one before it, so they can't run out of order.
    /// The caller keeps the slices and Wrap for the life of the program, since
    /// dropping the slices stops them, and hands the rest handle to the host
    /// bus task for its detach write.
    #[expect(
        dead_code,
        reason = "main calls start once the constructors have bodies"
    )]
    pub(crate) fn start(self) -> (PwmSlices, Wrap, LedRest) {
        let slices = PwmSlices::new(self.led_slice, self.stamp_slice, self.led_pin);
        let wrap = Wrap::new(self.plan_ch, self.stamp_ch, &slices);
        // The stamp is zero until the first wrap, at most one interval away
        wrap.wait_first_wrap();
        let rest = LedRest::new(&slices);

        // The hardware facts the design builds on, before USB can interrupt.
        // TODO: the call moves to `main`, awaited after Scribe is spawned,
        // when `start` is wired; see `docs/10_internals/sys_check.md`.
        #[cfg(debug_assertions)]
        sys_check::run(&slices, &wrap);

        (slices, wrap, rest)
    }
}
