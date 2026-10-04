//! Arrival: the USB handler that stamps each HID report and plans its press.
//!
//! Chained ahead of the host driver's handler on the USB interrupt. Steps 1 to
//! 7 of `docs/10_internals/rust_pwm_plan.md`; the body lands in phase 4, the
//! register accessors are here already.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// Declared ahead of the handler body that uses them.
#![expect(dead_code)]

use embassy_rp::interrupt::typelevel::{Handler, USBCTRL_IRQ};
use embassy_rp::pac;
use tlt_fake_core::UsbReport;

/// The HID interrupt slot: 1.
///
/// The HID pipe is the only interrupt pipe the fake opens, and the driver hands
/// out the lowest free slot.
pub const HID_INT_EP: usize = 1;

/// The HID slot's bits in `BUFF_STATUS`: the pair for slot 1.
pub const HID_BUFF_STATUS_MASK: u32 = 0b11 << (HID_INT_EP * 2);

/// Arrival: the handler type `bind_interrupts!` lists first.
///
/// Runs from RAM and never logs. Empty until phase 4.
pub struct Arrival;

impl Handler<USBCTRL_IRQ> for Arrival {
    unsafe fn on_interrupt() {}
}

/// The HID slot's `BUFF_STATUS` bits: set while a report sits in its buffer.
///
/// Read only; the driver's handler clears them.
pub fn hid_report_ready() -> bool {
    pac::USB.buff_status().read().0 & HID_BUFF_STATUS_MASK != 0
}

/// The HID buffer address: the DPRAM offset of the slot's buffer.
///
/// The driver programmed it into the slot's control word. Interrupt endpoint
/// `n` is control word `n - 1`, as EP0 has none.
pub fn hid_buffer_address() -> u16 {
    pac::USB_DPRAM
        .ep_in_control(HID_INT_EP - 1)
        .read()
        .buffer_address()
}

/// The report read: the eight bytes at the slot's buffer address.
pub fn read_report() -> UsbReport {
    todo!("DPRAM read at the buffer address, phase 4")
}
