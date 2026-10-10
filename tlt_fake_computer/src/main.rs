//! Fake computer firmware: init, binding, priorities, and boot lines.
//!
//! The units live under `led/`. Phase 1: the LED path as declarations and
//! stubs, laid out per `docs/10_internals/code_layout.md`, so each mechanism on
//! `docs/10_internals/rust_shared_data.md` holds against Embassy's types before
//! the bodies are written.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#![no_std]
#![no_main]

mod led;

use defmt::{info, unwrap};
use embassy_executor::Spawner;
use embassy_rp::bind_interrupts;
use embassy_rp::config::Config;
use embassy_rp::interrupt::{self, InterruptExt, Priority};
use embassy_rp::peripherals::USB;
use tlt_fake_core::params;
use {defmt_rtt as _, panic_probe as _};

// Linked but unused until the host-enumeration phase
use embassy_usb_host as _;

/// UART Baud rate for forwarding the CDC data.
///
// TODO: the UART baud becomes a constant beside the UART setup,
// when the forwarder lands in phase 3 in forwarder.rs.
const UART_BAUD_RATE: u32 = 115_200;

// Arrival runs first on the USB interrupt, then the driver's handler.
// Irqs itself is handed to the driver in the host-enumeration phase.
bind_interrupts!(
    struct Irqs {
        USBCTRL_IRQ => led::Arrival, embassy_rp::usb::host::InterruptHandler<USB>;
    }
);

/// The priority table putting USB alone at P0.
///
/// Everything else at P1. Every interrupt resets to P0, so
/// each is set, and in one place.
///
/// See `docs/10_internals/rust_units.md`.
fn set_priorities() {
    interrupt::USBCTRL_IRQ.set_priority(Priority::P0);
    interrupt::TIMER0_IRQ_0.set_priority(Priority::P1);
    interrupt::DMA_IRQ_0.set_priority(Priority::P1);
    interrupt::UART0_IRQ.set_priority(Priority::P1);
}

/// Init, set priorities, the interrupt binding, and the boot lines.
///
/// Runs on embassy-rp's executor, entered through `cortex_m_rt::entry`,
/// as Embassy's own rp examples do.
#[embassy_executor::main(
    executor = "embassy_rp::executor::Executor",
    entry = "cortex_m_rt::entry"
)]
async fn main(spawner: Spawner) {
    // Bring up clocks and the time driver
    let p = embassy_rp::init(Config::default());
    set_priorities();

    // Take the LED path's peripherals before anything else can.
    // `LedPath::start` runs them, once its constructors have bodies.
    #[expect(
        clippy::no_effect_underscore_binding,
        reason = "holds the peripherals until main calls start"
    )]
    let _led_path = led::LedPath {
        led_slice: p.PWM_SLICE7,
        stamp_slice: p.PWM_SLICE4,
        led_pin: p.PIN_15,
        plan_ch: p.DMA_CH0,
        stamp_ch: p.DMA_CH1,
    };

    // The task function hands back the token, or a pool-exhausted error
    spawner.spawn(unwrap!(led::scribe()));

    info!("event=sys_boot version={}", env!("CARGO_PKG_VERSION"));
    info!(
        "event=sys_config delay_us={} interval_us={} background={} baud={}",
        params::INPUT_PROCESSING_DELAY.us(),
        params::LED_REFRESH_INTERVAL.us(),
        params::LED_BACKGROUND.name(),
        UART_BAUD_RATE,
    );
}
