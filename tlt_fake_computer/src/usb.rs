//! The USB host: the bus task, and the opens of the tester's two interfaces.
//!
//! The bus task serves one device, the tester, at the root port: it waits
//! for the attach, enumerates, opens HID and CDC under their connect
//! deadlines, keeps HID polled, and tears down at the detach.
//! Each open's outcome goes to the status, whose link per interface knows
//! the spec's log line for it.
//!
//! What the three modules share is here: the bus handle's type, the
//! enumerated device the class drivers are built from, and the wait that
//! leaves an open to its deadline.
//!
//! The spec is the Connection lifecycle in `docs/09_reference/hid.md`, the
//! CDC lifecycle in `cdc.md`, and the USB and link lines in `swd_log.md`;
//! the design is the Host bus task row in `docs/10_internals/rust_units.md`.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

mod bus;
mod cdc;
mod hid;

pub(crate) use bus::bus;

use core::future::pending;

use embassy_rp::peripherals::USB;
use embassy_rp::usb::host::Allocator;
use embassy_usb_host::BusHandle;
use embassy_usb_host::handler::EnumerationInfo;

/// The bus handle: pipe allocation and enumeration on the one controller.
///
/// The class drivers take it as their allocator.
type Handle = BusHandle<'static, Allocator<'static, USB>>;

/// The tester, enumerated: what the class drivers are built from.
///
/// Holds the device's address, and gives it back to the bus when dropped,
/// which the detach does by dropping the device work.
struct Device<'a> {
    /// The address assigned and the device descriptor read.
    info: EnumerationInfo,
    /// The configuration descriptor, where each class driver finds its
    /// interface and endpoints.
    config: &'a [u8],
    /// The bus the address goes back to.
    handle: &'a Handle,
}

impl Drop for Device<'_> {
    fn drop(&mut self) {
        self.handle.free_address(self.info.device_address);
    }
}

/// Leaves an open to its deadline, which reports the spec's timeout.
///
/// Never returns: the branch for what the lifecycle lists no outcome for, a
/// device without the interface or a request that got no answer.
/// The spec's timer runs out and logs `hid_none` or `cdc_none`.
async fn left_to_deadline<T>() -> T {
    pending().await
}
