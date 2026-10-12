//! Opening the tester's HID interface, and keeping it polled.
//!
//! `HidHost` on the interface, then the boot protocol and an idle rate of 0.
//! The spec's refused is a stall on the boot-protocol request alone: the
//! class folds a stall on the idle request into success, and a tester that
//! keeps a nonzero idle rate only repeats unchanged reports, which the
//! new-press rule ignores.
//!
//! The spec is the HID connection section of `docs/09_reference/hid.md`.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use defmt::warn;
use embassy_time::Duration;
use embassy_usb_driver::host::PipeError;
use embassy_usb_host::class::hid::{HidError, HidHost, PROTOCOL_BOOT};
use tlt_fake_core::UsbReport;
use tlt_fake_core::usb::Outcome;

use super::{Device, Handle, left_to_deadline};

/// Time, after the attach, the status LED goes red if HID doesn't open.
pub(super) const HID_CONNECT_TIMEOUT: Duration = Duration::from_secs(8);

/// Report ID 0: the idle rate applies to every report.
const ALL_REPORTS: u8 = 0;

/// Idle rate 0: a report only when it changes.
const NO_IDLE_REPEAT: u8 = 0;

/// The HID class driver on the tester's keyboard interface.
pub(super) type Hid = HidHost<'static, Handle>;

/// Opens the HID interface: the boot protocol, then the idle rate.
///
/// A stall on the boot-protocol request is the spec's refused. A device
/// with no HID interface, or a request with no answer, is left to the
/// deadline.
pub(super) async fn open(handle: &Handle, device: &Device<'_>) -> Result<Hid, Outcome> {
    let mut hid = match HidHost::new(handle, device.config, &device.info) {
        Ok(hid) => hid,
        Err(err) => {
            warn!("hid: no interface to open: {}", err);
            left_to_deadline().await
        }
    };

    match hid.set_protocol(PROTOCOL_BOOT).await {
        Ok(()) => {}
        Err(HidError::Transfer(PipeError::Stall)) => return Err(Outcome::Stalled),
        Err(err) => {
            warn!("hid: the boot-protocol request got no answer: {}", err);
            return left_to_deadline().await;
        }
    }

    // The open is decided on the protocol; a failed idle request only
    // means repeated reports, which Arrival ignores
    if let Err(err) = hid.set_idle(ALL_REPORTS, NO_IDLE_REPEAT).await {
        warn!("hid: the idle request got no answer: {}", err);
    }
    Ok(hid)
}

/// Keeps the interrupt endpoint polled until a read fails; returns the failure.
///
/// Each read re-arms the endpoint, and a report left unread would hold the
/// next, so the reads run back to back. The bytes are Arrival's, from the
/// buffer, in phase 4; here they're dropped.
/// In the pinned driver, the one failure is a report longer than a boot
/// keyboard's.
pub(super) async fn poll(mut hid: Hid) -> HidError {
    let mut report = [0_u8; size_of::<UsbReport>()];
    loop {
        if let Err(err) = hid.read(&mut report).await {
            return err;
        }
    }
}
