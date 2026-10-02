//! Fake computer firmware: scaffolding that boots and logs one line.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#![no_std]
#![no_main]

use defmt::info;
use embassy_executor::Spawner;
use {defmt_rtt as _, panic_probe as _};

// Linked but unused until the host-enumeration phase
use embassy_usb_host as _;

// embassy-rp supplies the executor, as in Embassy's own rp examples
#[embassy_executor::main(
    executor = "embassy_rp::executor::Executor",
    entry = "cortex_m_rt::entry"
)]
async fn main(_spawner: Spawner) {
    // Bring up clocks and the time driver
    let _p = embassy_rp::init(Default::default());

    // The core value is a placeholder that keeps the core crate linked
    info!("event=sys_boot core={}", tlt_fake_core::placeholder());
}
