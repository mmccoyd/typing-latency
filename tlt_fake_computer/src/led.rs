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
pub(crate) mod sys_check;
mod wrap;

pub(crate) use arrival::Arrival;
pub(crate) use pwm_slices::LedRest;
pub(crate) use scribe::scribe;

use embassy_rp::Peri;
use embassy_rp::peripherals::{DMA_CH0, DMA_CH1, PIN_15, PWM_SLICE4, PWM_SLICE7};
use static_cell::StaticCell;

use pwm_slices::PwmSlices;
use wrap::Wrap;

/// The slices, parked for the program by `start`.
///
/// Dropping a slice driver stops its slice, and `main` returns.
static SLICES: StaticCell<PwmSlices> = StaticCell::new();

/// Wrap, parked for the program by `start`, beside the slices it paces by.
static WRAP: StaticCell<Wrap> = StaticCell::new();

/// The LED path's peripherals: taken at boot so nothing else can.
///
/// `start` consumes them.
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

/// The started LED path's handles: what `LedPath::start` hands back.
///
/// The slices and Wrap are parked for the program; the references are
/// what reaches them.
pub(crate) struct LedHandles {
    /// The running slices: the system check's, and Scribe's from phase 4.
    #[cfg_attr(
        not(debug_assertions),
        expect(
            dead_code,
            reason = "the system check, a debug build's, reads it until Scribe takes it in phase 4"
        )
    )]
    pub slices: &'static PwmSlices,
    /// Wrap, armed: the system check's proof the channels run.
    #[cfg_attr(
        not(debug_assertions),
        expect(dead_code, reason = "the system check, a debug build's, is its reader")
    )]
    pub wrap: &'static Wrap,
    /// The rest handle, for the host bus task's detach write.
    pub rest: LedRest,
}

impl LedPath {
    /// Starts the LED path: the slices, Wrap on their wraps, the first wrap.
    ///
    /// Each step takes the one before it, so they can't run out of order.
    /// The slices and Wrap are parked here for the life of the program, and
    /// the references go to the system check and Scribe; the rest handle goes
    /// to the host bus task for its detach write.
    /// Can run only once, since the peripherals are move-only tokens.
    pub(crate) fn start(self) -> LedHandles {
        let slices = PwmSlices::new(self.led_slice, self.stamp_slice, self.led_pin);
        let wrap = Wrap::new(self.plan_ch, self.stamp_ch, &slices);
        // The stamp is zero until the first wrap, at most one interval away
        wrap.wait_first_wrap();
        let rest = LedRest::new(&slices);

        LedHandles {
            slices: SLICES.init(slices),
            wrap: WRAP.init(wrap),
            rest,
        }
    }
}
