//! Arrival USB handler stamping each HID report and planning its press.
//!
//! Chained ahead of the host driver's handler on the USB interrupt.
//! `on_report` is steps 1 to 8 of `docs/10_internals/rust_pwm_plan.md`, one
//! line or helper per step. The handler doesn't call it until phase 4, when
//! the steps it's built from have bodies.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// Declared ahead of the handler that calls them. A debug build's system check
// names `on_report` for its placement, which keeps the path live there.
#![cfg_attr(
    not(debug_assertions),
    expect(dead_code, reason = "the USB handler calls on_report in phase 4")
)]

use core::num::NonZeroU16;
use core::sync::atomic::{AtomicU8, Ordering};

use embassy_rp::interrupt::typelevel::{Handler, USBCTRL_IRQ};
use embassy_rp::pac;
use embassy_sync::blocking_mutex::raw::CriticalSectionRawMutex;
use embassy_sync::channel::Channel;
use tlt_fake_core::led::press::new_press;
use tlt_fake_core::led::tick::{Planner, wrapped_between};
use tlt_fake_core::{Key, Keypress, Micros32, Plan, UsbReport, params};

use super::clock;
use super::pwm_slices::PwmSlices;
use super::wrap::WRAP_STAMP;

/// The Keypress channel: one Keypress per new press,
/// send by Arrival, with its USB report.
///
/// Pushed by Arrival with `try_send` and awaited by Scribe.
pub(super) static KEYPRESSES: Channel<CriticalSectionRawMutex, Keypress, KEYPRESS_DEPTH> =
    Channel::new();

/// The channel's depth.
///
/// Reports arrive at most once per polling interval, a millisecond,
/// and Scribe should normally drain the channel within a few polling intervals,
/// so a few slots is plenty.
const KEYPRESS_DEPTH: usize = 8;

/// The USB interrupt handler that stamps each HID report and plans its press.
///
/// Must be listed ahead of the driver's handler in `main`'s
/// `bind_interrupts!`, so that handler can't delay the stamp, and so this
/// one reads the HID slot's `BUFF_STATUS` bits before that handler clears
/// them.
///
/// Runs from RAM and never logs. Empty until phase 4, when it calls
/// `on_report`.
pub(crate) struct Arrival;

impl Handler<USBCTRL_IRQ> for Arrival {
    unsafe fn on_interrupt() {}
}

/// The HID handler, Arrival's steps, as associated functions.
///
/// Arrival has no `self`; `on_interrupt` calls `on_report` from phase 4.
impl Arrival {
    /// The planner, with the build's interval and delay.
    ///
    /// The system check plans its synthetic presses with it.
    pub(super) const PLANNER: Planner = Planner::new(
        params::LED_REFRESH_INTERVAL.span(),
        params::INPUT_PROCESSING_DELAY.span(),
    );

    /// The HID interrupt slot: 1.
    ///
    /// The HID pipe is the only interrupt pipe the fake opens, and the driver
    /// hands out the lowest free slot.
    const HID_INT_EP: usize = 1;

    /// The HID slot's bits in `BUFF_STATUS`: the pair for slot 1.
    const HID_BUFF_STATUS_MASK: u32 = 0b11 << (Self::HID_INT_EP * 2);

    /// The press path: from a HID report in its buffer to the plan written.
    ///
    /// Returns early on any USB event that isn't a new press.
    ///
    /// Placed in `.data`, so the reset handler copies it into RAM and no
    /// flash fetch is on the path; its helpers are `inline(always)` to run
    /// from there too. `inline(never)` keeps it out of the trampoline, which
    /// stays in flash. The system check reports where the address landed.
    #[inline(never)]
    #[unsafe(link_section = ".data.ram_func")]
    pub(super) fn on_report() {
        /// The prior key in the last HID report, for detecting a new press.
        ///
        /// Local to `on_report`, so nothing else can name it.
        static PRIOR_KEY: PriorKey = PriorKey::new();

        // Step 1: the stamp comes first, so nothing below delays it
        let arrival = clock::now();

        // Steps 2 and 3: a CDC completion or a NAKed poll leaves no report
        let Some(usb_report) = Self::pending_report() else {
            return;
        };

        // Step 4: the frame number, read on every report; the read has no side
        // effect
        let usb_frame = pac::USB.sof_rd().read().count();

        // Step 5: a held key or a repeat writes nothing and tells Scribe nothing
        let Some(key) = PRIOR_KEY.new_press(usb_report.key()) else {
            return;
        };

        // Steps 6 and 7
        let plan = Self::plan_and_write(arrival, key);

        // Step 8
        // TODO: count the drop when the channel is full, with a `fetch_add` on
        // an atomic Scribe reads; tentative in
        // `docs/10_internals/rust_shared_data.md`
        let keypress = Keypress {
            key,
            arrival,
            plan,
            usb_frame,
            usb_report,
        };
        KEYPRESSES.try_send(keypress).ok();
    }

    /// Plans a press and writes its plan, again if a wrap landed meanwhile.
    ///
    /// A wrap between the two counter reads shifts Current, Next, and After,
    /// so the plan is made again against the new stamp.
    /// The tick comes out the same, being counted from the arrival;
    /// what changes is which words get written.
    /// One redo is the most there can be: a second needs two wraps a few
    /// microseconds apart.
    #[inline(always)]
    fn plan_and_write(arrival: Micros32, key: Key) -> Plan {
        loop {
            let first = Self::settled_counter();
            let plan = Self::PLANNER.plan(arrival, WRAP_STAMP.load());
            PwmSlices::commit(plan, key);
            if !wrapped_between(first, PwmSlices::counter()) {
                return plan;
            }

            // A Next plan leaves at least the processing delay before its tick,
            // so a wrap after one means the handler stalled that long.
            // The redo then reports the press late, though the register may
            // already be written.
            defmt::debug_assert!(
                !matches!(plan, Plan::Next(_)),
                "a wrap landed after a press was planned for Next"
            );
        }
    }

    /// The slice counter, once it's past 0.
    ///
    /// At 0 the wrap has happened but Wrap's copy and stamp may not have landed,
    /// so the stamp and register could still describe the old ticks.
    /// The spin is a microsecond at most.
    /// The system check's timed spin starts from one too.
    #[inline(always)]
    pub(super) fn settled_counter() -> NonZeroU16 {
        loop {
            let Some(counter) = NonZeroU16::new(PwmSlices::counter()) else {
                continue;
            };
            return counter;
        }
    }

    /// The pending HID report: the slot's buffer, if a report sits in it.
    ///
    /// The buffer is valid only while the slot's `BUFF_STATUS` bits are set,
    /// so the check and the read are one call.
    #[inline(always)]
    fn pending_report() -> Option<UsbReport> {
        Self::hid_report_ready().then(Self::read_report)
    }

    /// The HID slot's `BUFF_STATUS` bits: set while a report sits in its buffer.
    ///
    /// Read only; the driver's handler clears them.
    #[inline(always)]
    fn hid_report_ready() -> bool {
        pac::USB.buff_status().read().0 & Self::HID_BUFF_STATUS_MASK != 0
    }

    /// The HID buffer address: the DPRAM offset of the slot's buffer.
    ///
    /// The driver programmed it into the slot's control word. Interrupt endpoint
    /// `n` is control word `n - 1`, as EP0 has none.
    #[expect(dead_code, reason = "read_report reads at it, phase 4")]
    #[inline(always)]
    fn hid_buffer_address() -> u16 {
        pac::USB_DPRAM
            .ep_in_control(Self::HID_INT_EP - 1)
            .read()
            .buffer_address()
    }

    /// The report read: the eight bytes at the slot's buffer address.
    #[inline(always)]
    fn read_report() -> UsbReport {
        todo!("DPRAM read at the buffer address, phase 4")
    }
}

/// The prior key's cell: the one word of state Arrival keeps between reports.
///
/// Only the handler touches it, in one swap per report.
struct PriorKey(AtomicU8);

impl PriorKey {
    /// No key, as before the first report.
    const fn new() -> Self {
        Self(AtomicU8::new(Self::encode(None)))
    }

    /// This report's key, if it's a new press, remembering it for the next.
    ///
    /// A report with no key clears the memory, so a release or an
    /// `ErrorRollOver` makes the next press of the same key new.
    #[inline(always)]
    fn new_press(&self, now: Option<Key>) -> Option<Key> {
        let prior = Self::decode(self.0.swap(Self::encode(now), Ordering::Relaxed));
        new_press(prior, now)
    }

    /// A key as the stored byte.
    #[inline(always)]
    const fn encode(key: Option<Key>) -> u8 {
        match key {
            None => 0,
            Some(Key::Hash) => 1,
            Some(Key::Backspace) => 2,
        }
    }

    /// The stored byte as a key; only `encode` writes it.
    #[inline(always)]
    const fn decode(byte: u8) -> Option<Key> {
        match byte {
            1 => Some(Key::Hash),
            2 => Some(Key::Backspace),
            _ => None,
        }
    }
}
