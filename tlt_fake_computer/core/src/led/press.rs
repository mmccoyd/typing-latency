//! Keypresses and Keys the fake acts on, and how each would change the LED.
//!
//! For the context, see `docs/09_reference/hid.md`.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use core::sync::atomic::{AtomicU8, Ordering};

use crate::params::{self, Background};
use crate::time::Micros32;

use super::tick::Plan;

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
    #[inline(always)]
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

/// The prior key's cell: the one word of state Arrival keeps between reports.
///
/// Only the handler touches it, in one swap per report, so it lives in a
/// static local to `Arrival::on_report`. A `Key` or none, as one byte; the
/// byte never leaves the cell.
#[derive(Debug)]
pub struct PriorKey(AtomicU8);

impl PriorKey {
    /// No key, as before the first report.
    pub const fn new() -> Self {
        Self(AtomicU8::new(Self::encode(None)))
    }

    /// This report's key, if it's a new press, remembering it for the next.
    ///
    /// A report with no key clears the memory, so a release or an
    /// `ErrorRollOver` makes the next press of the same key new.
    #[must_use = "the key is already remembered, so a dropped press is lost"]
    #[inline(always)]
    pub fn new_press(&self, now: Option<Key>) -> Option<Key> {
        let prior = Self::decode(self.0.swap(Self::encode(now), Ordering::Relaxed));
        now.filter(|&key| prior != Some(key))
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

impl Default for PriorKey {
    fn default() -> Self {
        Self::new()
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

    /// Each case is a run of report keys, through one cell as Arrival's.
    fn presses(keys: &[Option<Key>]) -> [Option<Key>; 4] {
        let prior = PriorKey::new();
        let mut out = [None; 4];
        for (slot, &now) in out.iter_mut().zip(keys) {
            *slot = prior.new_press(now);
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
