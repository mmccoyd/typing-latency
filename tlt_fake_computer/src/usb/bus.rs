//! The host bus task: attach, enumerate, open, serve, detach, again.
//!
//! One `select` per attach, over the next bus event and the device work.
//! A detach doesn't end a pending transfer, so the work is dropped from
//! outside: in the pinned driver an interrupt read re-arms itself and
//! returns only on a packet, and a bulk read has no timeout, so neither
//! would notice the tester leaving.
//!
//! The lifecycle timers of `hid.md` and `cdc.md` are the opens' deadlines,
//! counted from the attach; a detach dropping an open still waiting is the
//! spec's "stops the timer."
//! Each outcome goes to `STATUS`, and the line its `Link` names is logged
//! here.
//!
//! The lines are `usb_attach` and `usb_detach` and the link events in
//! `docs/09_reference/swd_log.md`.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use core::convert::Infallible;
use core::future::{Future, pending};

use defmt::{info, warn};
use embassy_futures::select::{Either, select};
use embassy_rp::Peri;
use embassy_rp::peripherals::USB;
use embassy_rp::usb::host::Driver;
use embassy_time::{Instant, Timer, with_deadline};
use embassy_usb_driver::Speed;
use embassy_usb_host::{BusRoute, BusState};
use tlt_fake_core::usb::{Interface, Outcome};

use super::{Device, Handle, cdc, hid};
use crate::led::LedRest;
use crate::status_led::STATUS;

/// Room for the configuration descriptor, with everything nested in it.
///
/// The tester's, HID and CDC with its association, is well under a hundred
/// bytes; this is what Embassy's enumeration example allows.
const CONFIG_BUF: usize = 512;

/// The bus-wide state: the addresses in use.
///
/// One device ever, the tester at the root port; the stack keeps it anyway.
static BUS_STATE: BusState = BusState::new();

/// Serves the tester for the life of the program.
///
/// Takes the USB peripheral, binding `Irqs` to the driver, and the LED's
/// rest handle for the detach write.
#[embassy_executor::task]
pub(crate) async fn bus(usb: Peri<'static, USB>, rest: LedRest) -> ! {
    let driver = Driver::new(usb, crate::Irqs);
    let (mut controller, handle) = embassy_usb_host::bus(driver, &BUS_STATE);
    loop {
        // The driver resets the bus before reporting the attach, so the
        // device is in its default state at the attach instant
        let speed = controller.wait_for_connection().await;
        let attached_at = Instant::now();
        info!("event=usb_attach fake_us={}", attached_at.as_micros());

        // The device work runs until the next bus event, the only one the
        // driver reports while attached being the detach. Dropping the work
        // drops an open still waiting, its deadline, the handlers, and the
        // device, which frees its address.
        let work = serve(&handle, speed, attached_at);
        match select(controller.wait_for_device_event(), work).await {
            Either::First(_detach) => {}
            Either::Second(never) => match never {},
        }

        // The LED first, since a press in flight could have lit it; then the
        // links back to waiting, which logs a loss for each that had opened
        rest.rest();
        info!("event=usb_detach fake_us={}", Instant::now().as_micros());
        report(Interface::Hid, Outcome::Detached);
        report(Interface::Cdc, Outcome::Detached);
    }
}

/// The device work, from the attach to the detach: enumerate, open both
/// interfaces under their deadlines, then keep HID polled.
///
/// Never returns on its own; the bus task drops it at the detach.
async fn serve(handle: &Handle, speed: Speed, attached_at: Instant) -> Infallible {
    let mut config = [0_u8; CONFIG_BUF];
    let device = enumerate(handle, speed, &mut config).await;

    // Each open under the spec's timer, a deadline from the attach; HID
    // first, the primary job. The opens are built only once there's a
    // device to open.
    let hid = opened(
        Interface::Hid,
        under_deadline(
            attached_at + hid::HID_CONNECT_TIMEOUT,
            device.as_ref().map(|device| hid::open(handle, device)),
        )
        .await,
    );
    let cdc = opened(
        Interface::Cdc,
        under_deadline(
            attached_at + cdc::CDC_CONNECT_TIMEOUT,
            device.as_ref().map(|device| cdc::open(handle, device)),
        )
        .await,
    );

    // Until the detach: keep the HID endpoint polled, so the tester's reports
    // keep coming. The CDC stream's reads are the forwarder's, phase 3; the
    // handler is held open meanwhile.
    let _cdc = cdc;
    if let Some(hid) = hid {
        let err = hid::poll(hid).await;
        warn!("hid: polling stopped: {}", err);
    }
    pending().await
}

/// Enumerates the attached device: address, descriptors, configuration set.
///
/// A failure leaves no device, so both opens run out their deadlines; the
/// spec's lifecycle has no enumeration branch.
///
/// # Panics
///
/// When the driver reports more configuration bytes than `config` holds.
async fn enumerate<'a>(
    handle: &'a Handle,
    speed: Speed,
    config: &'a mut [u8],
) -> Option<Device<'a>> {
    match handle.enumerate(BusRoute::Direct(speed), config).await {
        Ok((info, len)) => {
            let config =
                defmt::unwrap!(config.get(..len), "the driver wrote len bytes into config");
            Some(Device {
                info,
                config,
                handle,
            })
        }
        Err(err) => {
            warn!("usb: enumeration failed: {}", err);
            None
        }
    }
}

/// Runs an open under its deadline from the attach, the spec's connect timer.
///
/// With nothing enumerated there's no open to run, and the deadline reports
/// the timeout when it comes.
async fn under_deadline<H>(
    deadline: Instant,
    open: Option<impl Future<Output = Result<H, Outcome>>>,
) -> Result<H, Outcome> {
    let Some(open) = open else {
        Timer::at(deadline).await;
        return Err(Outcome::TimedOut);
    };
    with_deadline(deadline, open)
        .await
        .unwrap_or(Err(Outcome::TimedOut))
}

/// Reports an open's outcome; the handler, if it opened.
fn opened<H>(interface: Interface, result: Result<H, Outcome>) -> Option<H> {
    match result {
        Ok(handler) => {
            report(interface, Outcome::Opened);
            Some(handler)
        }
        Err(outcome) => {
            report(interface, outcome);
            None
        }
    }
}

/// Reports what happened to an interface, and logs the line the spec gives it.
fn report(interface: Interface, outcome: Outcome) {
    if let Some(event) = STATUS.observe(interface, outcome) {
        info!("event={} fake_us={}", event, Instant::now().as_micros());
    }
}
