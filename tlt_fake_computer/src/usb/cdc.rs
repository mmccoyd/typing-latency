//! Opening the tester's CDC interface.
//!
//! `CdcAcmHost` on the interface pair, then DTR asserted once per
//! enumeration, which the tester's `write` waits on.
//! The stream's reads are the forwarder's, phase 3.
//!
//! The spec is the CDC lifecycle in `docs/09_reference/cdc.md`.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use defmt::warn;
use embassy_time::Duration;
use embassy_usb_driver::host::PipeError;
use embassy_usb_host::class::cdc_acm::{CdcAcmError, CdcAcmHost};
use tlt_fake_core::usb::Outcome;

use super::{Device, Handle, left_to_deadline};

/// Time, after the attach, the status LED goes blue if CDC doesn't open.
pub(super) const CDC_CONNECT_TIMEOUT: Duration = Duration::from_secs(8);

/// DTR set: the tester's `write` loops until it is.
const DTR: bool = true;

/// RTS clear: nothing on the tester reads it.
const RTS: bool = false;

/// The CDC ACM class driver on the tester's results interface.
pub(super) type Cdc = CdcAcmHost<'static, Handle>;

/// Opens the CDC interface and asserts DTR.
///
/// A stall on the request is the spec's refused. A device with no CDC
/// interface, or a request with no answer, is left to the deadline.
pub(super) async fn open(handle: &Handle, device: &Device<'_>) -> Result<Cdc, Outcome> {
    let mut cdc = match CdcAcmHost::new(handle, device.config, &device.info) {
        Ok(cdc) => cdc,
        Err(err) => {
            warn!("cdc: no interface to open: {}", err);
            left_to_deadline().await
        }
    };

    match cdc.set_control_line_state(DTR, RTS).await {
        Ok(()) => Ok(cdc),
        Err(CdcAcmError::Transfer(PipeError::Stall)) => Err(Outcome::Stalled),
        Err(err) => {
            warn!("cdc: the DTR request got no answer: {}", err);
            left_to_deadline().await
        }
    }
}
