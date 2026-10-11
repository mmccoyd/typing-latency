//! Keypresses and Keys the fake acts on, and how each would change the LED.
//!
//! For the context, see `docs/09_reference/hid.md`.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use crate::params::{self, Background};

use super::tick::Plan;
use super::time::Micros32;

/// A key the fake acts on: either `Hash` or `Backspace`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Key {
    /// `#`: keycode `0x20` with a shift held (the spec's `CHAR`).
    Hash,
    /// Backspace: keycode `0x2A` with no shift (the spec's `BLANK`).
    Backspace,
}

impl Key {
    /// The `Key` the LED starts on and shows when no tester is attached.
    pub const RESTING: Self = Self::Backspace;

    /// Whether it lights the LED, given the compile-time background.
    ///
    /// On a dark background `Hash` lights the LED, on a light one `Backspace` does.
    #[inline(always)]
    pub const fn lights_led(self) -> bool {
        self.lights_led_on(params::LED_BACKGROUND)
    }

    /// Whether it lights the LED on the given background.
    pub const fn lights_led_on(self, background: Background) -> bool {
        match (background, self) {
            (Background::Dark, Self::Hash) | (Background::Light, Self::Backspace) => true,
            (Background::Dark, Self::Backspace) | (Background::Light, Self::Hash) => false,
        }
    }

    /// Its name for the log's `key=` field: `hash` or `backspace`.
    pub const fn name(self) -> &'static str {
        match self {
            Self::Hash => "hash",
            Self::Backspace => "backspace",
        }
    }
}

/// Details of a `Key`'s arrival and planned effect on the LED.
///
/// The keyboard sends every key that is held,
/// but only `#` and backspace can change the LED,
/// so only those become a `Keypress`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Keypress {
    /// The `Key` the press asked for.
    pub key: Key,
    /// The start time of the USB report's arrival interrupt.
    pub arrival: Micros32,
    /// The plan Arrival made for it: its tick, and whether it was written.
    pub plan: Plan,
    /// The USB frame number at arrival. Eleven bits, wrapping every 2.048 s.
    pub usb_frame: u16,
    /// The USB report as received. For the debugger. Not logged.
    pub usb_report: UsbReport,
}

/// A USB keyboard boot-protocol report.
///
/// The eight bytes as they were in the endpoint buffer.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct UsbReport(pub [u8; 8]);

impl UsbReport {
    /// The report the tester sends for a key: a modifier byte, a reserved
    /// byte, then the keycode in the first of six slots.
    ///
    /// `#` is keycode `0x20` under the left shift, `0x02`; backspace is
    /// `0x2A` with no modifier. The system check's synthetic presses carry
    /// these.
    pub const fn pressing(key: Key) -> Self {
        match key {
            Key::Hash => Self([0x02, 0, 0x20, 0, 0, 0, 0, 0]),
            Key::Backspace => Self([0, 0, 0x2A, 0, 0, 0, 0, 0]),
        }
    }

    /// The key this report presses, if the fake acts on it.
    ///
    /// `#` with a shift held, or backspace with none.
    /// An `ErrorRollOver` report, every keycode byte 0x01, decodes to `None`
    /// like a release, so `new_press` clears the prior key and sends
    /// nothing on.
    #[inline(always)]
    pub fn key(self) -> Option<Key> {
        todo!("report decode, phase 4")
    }
}

/// Returns the `now` `Key` if it differs from the `prior` `Key`.
///
/// For only forwarding a press that's new since the prior USB report.
#[inline(always)]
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

    /// Each case is a run of report keys, checked as Arrival would see them.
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
