//! Scanner for the CDC `pre_start` message time.
//!
//! It works one byte at a time, with no regex or JSON parser.
//! It builds a line buffer across packets to hold
//! a line's first [`MAX_LINE`] bytes,
//! and uses two line-prefix checks.
//! The task feeds it the stream's bytes and tells it when the stream ends;
//! it reads no clock, and the task stamps what it returns.
//! Bodies land in phase 3.
//!
//! The line rules are in `docs/09_reference/cdc.md`, under
//! "Scanning for `pre_start`."

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use heapless::Vec;

/// How much of a line is judged; the rest of a longer one is ignored.
pub const MAX_LINE: usize = 128;

/// The scanner's state: the current line and whether a `pre_start` is open.
///
/// A line past `MAX_LINE` bytes saturates `line`, which the prefix checks
/// and the value parse read as the line.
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

/// What one byte, or the stream's end, produced.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Found {
    /// Nothing yet.
    Nothing,
    /// The tester's clock from a `pre_start` document's `device_message_us`.
    TesterUs(u64),
    /// A `pre_start` document ended with no usable value: at its `}`, at
    /// the next document's `type` line, at a detach, or at a
    /// `device_message_us` line with no digits or a value past 64 bits.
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
    #[must_use = "a dropped `Found` is a `pre_start` left unstamped"]
    #[expect(clippy::needless_pass_by_ref_mut, reason = "the body lands in phase 3")]
    pub fn feed(&mut self, _byte: u8) -> Found {
        todo!("pre_start scan, phase 3")
    }

    /// Ends the stream, at a detach: back to a fresh scanner.
    ///
    /// Returns `Malformed` if a `pre_start` was open, the cut-off case.
    #[must_use = "a dropped `Found` is a cut-off `pre_start` left unlogged"]
    #[expect(clippy::needless_pass_by_ref_mut, reason = "the body lands in phase 3")]
    pub fn end_of_stream(&mut self) -> Found {
        todo!("cut-off pre_start and reset, phase 3")
    }
}

impl Default for Scanner {
    fn default() -> Self {
        Self::new()
    }
}
