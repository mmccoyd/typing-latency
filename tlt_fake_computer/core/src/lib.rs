//! Host-testable core of the fake computer firmware.
//!
//! The build parameters and the types the firmware's units pass
//! between them, with no embedded dependencies,
//! so they build and test on the host as well as the board.
//! The tick decision function joins them in phase 1's second half.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// no_std for the board, std under `cargo test-host`
#![cfg_attr(not(test), no_std)]

pub mod params;

/// The two keys the fake acts on, from `docs/09_reference/hid.md`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Key {
    /// `#`: keycode `0x20` with a shift held, putting `CHAR` under
    /// the sensor.
    Hash,
    /// Backspace: keycode `0x2A` with no shift, putting `BLANK` there.
    Backspace,
}

/// A press record: what Arrival hands Scribe, which logs it after the
/// tick. Times are the timer's low word, in microseconds.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Record {
    /// The timer when the report's arrival interrupt started.
    pub arrival_us: u32,
    /// Which key the report pressed.
    pub key: Key,
    /// The tick the press was planned for, written or not.
    pub planned_us: u32,
    /// The planned tick had passed, so the press was dropped unwritten.
    pub late: bool,
}
