//! Fake computer firmware with known typing latency for the tester to measure.
//!
//! It runs on a Pi Pico 2, RP2350,
//! as the USB host of the typing latency tester.
//! On each HID typed `#` or backspace it sets an LED
//! after a fixed delay, at the next refresh tick,
//! and logs the latency it created over SWD.
//! The tester's CDC results pass through UART to a real computer.
//! The real computer compares the two logs.
//!
//! The press to LED path has no task in it:
//! a USB interrupt handler, [`led::Arrival`], stamps and plans the press
//! and DMA carries the plan to the pin at the tick.
//!
//! Everything slower is an Embassy task on the thread-mode
//! executor: [`led::scribe`] logs each press after its tick,
//! [`status_led::status_led`] writes the status LED when its color changes,
//! [`usb::bus`] serves the tester's attach, enumeration, and opens;
//! the CDC forwarder follows in phase 3.
//! `USBCTRL_IRQ` alone runs at P0.
//!
//! `main` brings the board up in dependency order:
//! clocks, priorities, the LED path started, the tasks,
//! the `sys_boot` and `sys_config` lines,
//! the system check in a debug build,
//! the USB host after it,
//! then the end of the boot flash.
//!
//! Where things are:
//!
//! -   [`led`]: the HID to LED path, from report arrival to the pin and the
//!     log.
//! -   [`status_led`]: the status LED and the status it shows.
//! -   [`usb`]: the USB host, the bus task and the two interfaces' opens.
//! -   [`tlt_fake_core`]: the logic with no hardware in it, tested on the
//!     host, and the build [`params`].
//!
//! Documentation:
//!
//! -   `docs/10_internals/`: the design. `code_layout.md` maps units to
//!     modules, `rust_units.md` the tasks, handlers, and priorities, and
//!     `rust_shared_data.md` the statics.
//! -   `docs/13_development/dev_phases.md`: what's a `todo!` stub and when
//!     it fills in.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#![no_std]
#![no_main]
// The cycle counter and the critical section are the system check's,
// a debug build's; a release build has no user for either crate
#![cfg_attr(
    not(debug_assertions),
    expect(
        unused_crate_dependencies,
        reason = "cortex_m and critical_section serve the system check, a debug build's"
    )
)]

mod led;
mod status_led;
mod usb;

use defmt::{info, unwrap};
use embassy_executor::Spawner;
use embassy_rp::bind_interrupts;
use embassy_rp::config::Config;
use embassy_rp::interrupt::{self, InterruptExt as _, Priority};
use embassy_rp::peripherals::{DMA_CH2, PIO0, USB};
use embassy_time::{Instant, Timer};
use tlt_fake_core::params;
use {defmt_rtt as _, panic_probe as _};

/// UART baud for forwarding the CDC data.
//
// TODO: the UART baud becomes a constant beside the UART setup,
// when the forwarder lands in phase 3 in forwarder.rs.
const UART_BAUD_RATE: u32 = 115_200;

// Arrival runs first on the USB interrupt, then the driver's handler;
// the bus task hands Irqs to the driver.
// The PIO and DMA handlers are the status LED driver's; Wrap's channels
// raise no interrupt.
bind_interrupts!(
    struct Irqs {
        USBCTRL_IRQ => led::Arrival, embassy_rp::usb::host::InterruptHandler<USB>;
        PIO0_IRQ_0 => embassy_rp::pio::InterruptHandler<PIO0>;
        DMA_IRQ_0 => embassy_rp::dma::InterruptHandler<DMA_CH2>;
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
    interrupt::PIO0_IRQ_0.set_priority(Priority::P1);
}

/// Init, set priorities, start the LED path, the tasks, the boot lines, and
/// the system check.
///
/// Runs on embassy-rp's executor, entered through `cortex_m_rt::entry`,
/// as Embassy's own rp examples do.
///
/// # Panics
///
/// When a task's pool has no free slot at its spawn.
#[embassy_executor::main(
    executor = "embassy_rp::executor::Executor",
    entry = "cortex_m_rt::entry"
)]
async fn main(spawner: Spawner) {
    // Bring up clocks and the time driver
    let p = embassy_rp::init(Config::default());
    set_priorities();

    // Take the LED path's peripherals before anything else can, and start
    // it: slices running, Wrap armed, the first wrap stamped, both parked.
    // Scribe takes the slices in phase 4; the rest handle goes to the host
    // bus task for its detach write.
    let led_path = led::LedPath {
        led_slice: p.PWM_SLICE7,
        stamp_slice: p.PWM_SLICE4,
        led_pin: p.PIN_15,
        plan_ch: p.DMA_CH0,
        stamp_ch: p.DMA_CH1,
    };
    let led_handles = led_path.start();

    // Each task function hands back its token, or a pool-exhausted error.
    // The status LED first, so the boot green shows before the lines print.
    spawner.spawn(unwrap!(status_led::status_led(p.PIO0, p.PIN_16, p.DMA_CH2)));
    spawner.spawn(unwrap!(led::scribe()));

    info!("event=sys_boot version={}", env!("CARGO_PKG_VERSION"));
    info!(
        "event=sys_config delay_us={} interval_us={} background={} baud={}",
        params::INPUT_PROCESSING_DELAY.us(),
        params::LED_REFRESH_INTERVAL.us(),
        params::LED_BACKGROUND.name(),
        UART_BAUD_RATE,
    );

    // The hardware facts the design builds on, before USB can interrupt
    #[cfg(debug_assertions)]
    led::sys_check::run(led_handles.slices, led_handles.wrap).await;

    // USB starts after the check: the bus task takes the controller and
    // enables its interrupt
    spawner.spawn(unwrap!(usb::bus(p.USB, led_handles.rest)));

    // The boot flash runs from power on, the clock's zero, not from here
    Timer::at(Instant::from_ticks(0) + status_led::BOOT_FLASH).await;
    status_led::STATUS.boot_flash_done();
}
