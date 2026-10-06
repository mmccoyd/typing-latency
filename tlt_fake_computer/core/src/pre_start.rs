//! The `pre_start` scanner: finds `device_message_us` in the CDC stream.
//!
//! It works one byte at a time, with no regex or JSON parser.
//! A line buffer across packets, overlong lines dropped,
//! and two prefix checks.
//! Body lands in phase 3.
//!
//! For the details, see `docs/09_reference/cdc.md`.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use heapless::Vec;

/// The longest line kept; anything longer is dropped whole.
pub const MAX_LINE: usize = 128;

/// The scanner's state: the current line and whether a `pre_start` is open.
///
/// It may need a skipping field as well.
#[derive(Debug)]
#[expect(
    dead_code,
    reason = "feed reads the fields once it has a body, phase 3"
)]
pub struct Scanner {
    /// The current line's bytes so far, kept across packet boundaries.
    line: Vec<u8, MAX_LINE>,
    /// Whether the lines being scanned are inside a `pre_start` document.
    in_pre_start: bool,
}

/// What one byte produced.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Found {
    /// Nothing yet.
    Nothing,
    /// The tester's clock from a `pre_start` document's `device_message_us`.
    TesterUs(u64),
    /// A `pre_start` document ended without a readable value.
    Malformed,
}

impl Scanner {
    /// A fresh scanner at the start of a line.
    pub const fn new() -> Self {
        Self {
            line: Vec::new(),
            in_pre_start: false,
        }
    }

    /// Feeds one byte of the stream.
    pub fn feed(&mut self, _byte: u8) -> Found {
        todo!("pre_start scan, phase 3")
    }
}

impl Default for Scanner {
    fn default() -> Self {
        Self::new()
    }
}
