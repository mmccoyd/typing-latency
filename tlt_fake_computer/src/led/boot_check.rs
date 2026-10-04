//! The boot check: the hardware facts the design builds on.
//!
//! Checked once at init in a debug build and reported as `sys_check`. Stands in
//! for Arrival and Scribe with synthetic presses through the real decision
//! function and write path.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// Declared ahead of the init call that runs it.
#![expect(dead_code)]

/// Runs the check.
///
/// The wrap DREQs and the twin's alignment, the copy and its gap, and double
/// buffering. Nothing yet.
pub fn run() {}
