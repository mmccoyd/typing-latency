//! The bracket's start and end lines.
//!
//! The path's state, read the same way at both ends so the two compare by
//! eye, and where Arrival's handler landed.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use defmt::Format;
use tlt_fake_core::Key;

use super::rig::{after_next_wrap, register_key};
use crate::led::arrival::{Arrival, KEYPRESSES};
use crate::led::pwm_slices::PwmSlices;

/// The path's state, as both bracket lines print it.
///
/// Read the same way at the start and the end, so the two compare by eye.
pub(super) struct PathState {
    /// The compare register's key, Next's plan.
    next: Option<Key>,
    /// The held word's key, After's plan, read after a wrap copied it in.
    held: Option<Key>,
    /// The LED pin's level after that wrap: the old `next`'s level.
    pin_high: bool,
    /// Keypresses in the channel, waiting for Scribe.
    waiting: usize,
}

impl PathState {
    /// Reads the state, taking one wrap.
    ///
    /// The held word has no reader by design, so the register is read, then
    /// after a wrap read again as `held`, the copy having moved the word in.
    /// The pin then shows the first read's level, which confirms it.
    pub(super) async fn read(slices: &PwmSlices) -> Self {
        let next = register_key(slices);
        after_next_wrap(slices).await;
        Self {
            next,
            held: register_key(slices),
            pin_high: slices.pin_is_high(),
            waiting: KEYPRESSES.len(),
        }
    }
}

impl Format for PathState {
    fn format(&self, f: defmt::Formatter<'_>) {
        defmt::write!(
            f,
            "next={} held={} pin={} waiting={}",
            level_name(self.next),
            level_name(self.held),
            if self.pin_high { "high" } else { "low" },
            self.waiting
        );
    }
}

/// A register's key by the spec's name, `char` or `blank`.
const fn level_name(key: Option<Key>) -> &'static str {
    match key {
        Some(Key::Hash) => "char",
        Some(Key::Backspace) => "blank",
        None => "unknown",
    }
}

/// Where `Arrival::on_report` landed: `ram` when its address is in `.data`.
///
/// Its `link_section` puts it there and the reset handler copies it in;
/// `.data`'s bounds are the linker script's.
pub(super) fn arrival_placement() -> &'static str {
    unsafe extern "C" {
        /// The first byte of `.data` in RAM.
        static __sdata: u8;
        /// One past the last byte of `.data` in RAM.
        static __edata: u8;
    }
    // Only the addresses are taken, which needs no `unsafe`
    let start = (&raw const __sdata).addr();
    let end = (&raw const __edata).addr();
    let handler = (Arrival::on_report as *const ()).addr();
    if (start..end).contains(&handler) {
        "ram"
    } else {
        "flash"
    }
}
