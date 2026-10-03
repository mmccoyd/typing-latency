//! Fake computer firmware: the LED path's declarations and boot lines.
//!
//! Phase 1, first half: the statics, the record channel, the interrupt
//! bindings with an empty arrival handler, and the priorities,
//! so `cargo check` holds each mechanism on
//! `docs/10_internals/rust_shared_data.md` against Embassy's types
//! before any handler body is written.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#![no_std]
#![no_main]

mod hw;

use core::sync::atomic::AtomicU32;

use defmt::{info, unwrap};
use embassy_executor::Spawner;
use embassy_rp::bind_interrupts;
use embassy_rp::interrupt::typelevel::{Handler, USBCTRL_IRQ};
use embassy_rp::interrupt::{self, InterruptExt, Priority};
use embassy_rp::peripherals::USB;
use embassy_sync::blocking_mutex::raw::CriticalSectionRawMutex;
use embassy_sync::channel::Channel;
use tlt_fake_core::Record;
use tlt_fake_core::params;
use {defmt_rtt as _, panic_probe as _};

// Linked but unused until the host-enumeration phase
use embassy_usb_host as _;

// Shared data on the LED path.
// Statics nothing reads yet are allowed dead until their units land.

/// Now's tick time: `TIMERAWL` at the latest wrap.
/// Written by Wrap's stamp channel, read by Arrival and Scribe.
#[allow(dead_code)]
static WRAP_STAMP: AtomicU32 = AtomicU32::new(0);

/// After's plan: the compare word Wrap's copy channel moves into the
/// register at each wrap.
/// Written by Arrival and the detach path; a stale value repeats
/// Now's level.
#[allow(dead_code)]
static HELD_WORD: AtomicU32 = AtomicU32::new(hw::CC_BLANK);

/// The record channel: one record per HID report, pushed by Arrival
/// with `try_send` and awaited by Scribe.
static RECORDS: Channel<CriticalSectionRawMutex, Record, RECORD_DEPTH> = Channel::new();

/// The channel's depth: reports arrive at most once a millisecond and
/// Scribe drains each within a refresh interval, so a few slots is plenty.
const RECORD_DEPTH: usize = 8;

// Arrival runs first on the USB interrupt, then the driver's handler.
// Irqs itself is handed to the driver in the host-enumeration phase.
bind_interrupts!(
    #[allow(dead_code)]
    struct Irqs {
        USBCTRL_IRQ => Arrival, embassy_rp::usb::host::InterruptHandler<USB>;
    }
);

/// Arrival: stamps each HID report and plans its press,
/// ahead of the driver's handler.
/// Empty until phase 1's second half.
struct Arrival;

impl Handler<USBCTRL_IRQ> for Arrival {
    unsafe fn on_interrupt() {}
}

/// The priority table from `docs/10_internals/rust_units.md`:
/// USB alone at P0, everything else at P1.
/// Every interrupt resets to P0, so each is set, and in one place.
fn set_priorities() {
    interrupt::USBCTRL_IRQ.set_priority(Priority::P0);
    interrupt::TIMER_IRQ_0.set_priority(Priority::P1);
    interrupt::DMA_IRQ_0.set_priority(Priority::P1);
    interrupt::UART0_IRQ.set_priority(Priority::P1);
}

/// Scribe: logs each press after its tick.
/// Receives and drops until phase 1's second half.
#[embassy_executor::task]
async fn scribe() {
    loop {
        let _record = RECORDS.receive().await;
    }
}

// embassy-rp supplies the executor, as in Embassy's own rp examples
#[embassy_executor::main(
    executor = "embassy_rp::executor::Executor",
    entry = "cortex_m_rt::entry"
)]
async fn main(spawner: Spawner) {
    // Bring up clocks and the time driver
    let p = embassy_rp::init(Default::default());
    set_priorities();

    // Take the LED path's peripherals before anything else can
    let _led_path = hw::LedPath {
        led_slice: p.PWM_SLICE3,
        twin_slice: p.PWM_SLICE4,
        led_pin: p.PIN_7,
        copy_ch: p.DMA_CH0,
        stamp_ch: p.DMA_CH1,
    };

    // The task function hands back the token, or a pool-exhausted error
    spawner.spawn(unwrap!(scribe()));

    info!("event=sys_boot version={}", env!("CARGO_PKG_VERSION"));
    info!(
        "event=sys_config delay_us={} interval_us={} background={} baud={}",
        params::INPUT_PROCESSING_DELAY_US,
        params::LED_REFRESH_INTERVAL_US,
        params::LED_BACKGROUND.name(),
        115_200u32,
    );
}
