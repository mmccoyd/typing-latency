//! Keypresses the fake acts on, and how each would change the LED.
//!
//! Defines:
//!
//! -   `Key`: A key that could change the LED
//! -   `Keypress`: The details around a `Key`'s arrival and effect
//! -   `UsbReport`: The boot-protocol bytes the `Key` came with
//!
//! For the context, see `docs/09_reference/hid.md`.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use super::tick::Plan;
use super::time::Micros32;
use crate::params::{self, Background};

/// A key the fake acts on: either `Hash` or `Backspace`.
///
/// The user spec in `docs/09_reference/hid.md`
/// uses `CHAR` and `BLANK` as a layer of indirection
/// for what `Hash` and `Backspace` do.
/// Here, `Key`'s `lights_led` maps directly to whether the `Key`
/// lights the LED, using the compile-time const `Background`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Key {
    /// `#`, the spec's `CHAR`, keycode `0x20` with a shift held.
    Hash,
    /// Backspace, the spec's `BLANK`, keycode `0x2A` with no shift.
    Backspace,
}

impl Key {
    /// The `Key` the LED shows at rest: `Backspace`, the spec's `BLANK`.
    ///
    /// The held word starts here at boot, and a detach writes it back.
    pub const RESTING: Self = Self::Backspace;

    /// The key's name in the log: `hash` or `backspace`, the `key=` field.
    pub const fn name(self) -> &'static str {
        match self {
            Self::Hash => "hash",
            Self::Backspace => "backspace",
        }
    }

    /// Whether this `Key` lights the LED on the given background.
    ///
    /// On a dark background `Hash` lights the LED, on a light one `Backspace` does.
    pub const fn lights_led_on(self, background: Background) -> bool {
        match (background, self) {
            (Background::Dark, Self::Hash) | (Background::Light, Self::Backspace) => true,
            (Background::Dark, Self::Backspace) | (Background::Light, Self::Hash) => false,
        }
    }

    /// Whether this `Key` lights the LED, given the compile-time background.
    pub const fn lights_led(self) -> bool {
        self.lights_led_on(params::LED_BACKGROUND)
    }
}

/// Details of a `Key`'s arrival and planned effect on the LED.
///
/// The keyboard sends every key that is held,
/// but only `#` and backspace can change the LED,
/// so only those become a `Keypress`.
///
/// Arrival hands it to Scribe, to log after the tick.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Keypress {
    /// The `Key` the press asked for.
    pub key: Key,
    /// The start time of the USB report's arrival interrupt.
    pub arrival: Micros32,
    /// The plan Arrival made for it: its tick, and whether it was written.
    pub plan: Plan,
    /// The USB frame number at arrival, the `press` line's `frame` field.
    ///
    /// Eleven bits, so it wraps every 2.048 s.
    /// The tester logs the same number for the same frame as
    /// `hid_press_ack_frame`, which is how a `press` is matched to its `ab`.
    pub usb_frame: u16,
    /// The USB report as received; the ground truth.
    ///
    /// Kept for inspection in the debugger; not logged.
    pub usb_report: UsbReport,
}

/// A USB keyboard boot-protocol report.
///
/// The eight bytes as they sit in the endpoint buffer.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct UsbReport(pub [u8; 8]);

impl UsbReport {
    /// The key this report presses, if the fake acts on it.
    ///
    /// `#` with a shift held, or backspace with none.
    pub fn key(self) -> Option<Key> {
        todo!("report decode, phase 4")
    }
}

/// Arrival's new-press rule: this report's key, if the prior report lacked it.
///
/// `prior` and `now` are each report's `UsbReport::key`.
/// The caller stores `now` as the next call's `prior`,
/// so a release, or an `ErrorRollOver` report with no keys,
/// clears it and the next press of the same key counts as new.
pub fn new_press(prior: Option<Key>, now: Option<Key>) -> Option<Key> {
    match now {
        Some(key) if prior != Some(key) => Some(key),
        _ => None,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn lighting_follows_the_background() {
        assert!(Key::Hash.lights_led_on(Background::Dark));
        assert!(!Key::Backspace.lights_led_on(Background::Dark));
        assert!(!Key::Hash.lights_led_on(Background::Light));
        assert!(Key::Backspace.lights_led_on(Background::Light));
    }

    // Each case is a run of report keys, checked as Arrival would see them.
    fn presses(keys: &[Option<Key>]) -> [Option<Key>; 4] {
        let mut out = [None; 4];
        let mut prior = None;
        for (slot, &now) in out.iter_mut().zip(keys) {
            *slot = new_press(prior, now);
            prior = now;
        }
        out
    }

    #[test]
    fn a_held_key_is_one_press() {
        let hash = Some(Key::Hash);
        assert_eq!(presses(&[hash, hash, hash]), [hash, None, None, None]);
    }

    #[test]
    fn a_release_between_makes_a_second_press() {
        let hash = Some(Key::Hash);
        assert_eq!(presses(&[hash, None, hash]), [hash, None, hash, None]);
    }

    #[test]
    fn switching_keys_is_a_new_press() {
        let (hash, back) = (Some(Key::Hash), Some(Key::Backspace));
        assert_eq!(presses(&[hash, back, hash]), [hash, back, hash, None]);
    }

    #[test]
    fn no_key_is_never_a_press() {
        assert_eq!(presses(&[None, None]), [None; 4]);
    }
}
