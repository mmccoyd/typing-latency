//! Scribe: the task that logs each press after its tick.
//!
//! `tlt_fake_core::scribe::Scribe` does the bookkeeping. Receives and drops
//! until phase 4.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use super::KEYPRESSES;

/// Scribe: woken by each `Keypress`, prints the press lines.
///
/// `press`, `replaced_press`, `late_press`, and in a debug build `debug_press`.
#[embassy_executor::task]
pub async fn scribe() {
    loop {
        let _keypress = KEYPRESSES.receive().await;
    }
}
