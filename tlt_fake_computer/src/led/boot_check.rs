//! The boot check: the hardware facts the design builds on.
//!
//! Checked once at init in a debug build and reported as `sys_check`. Stands in
//! for Arrival and Scribe with synthetic presses through the real decision
//! function and write path.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// Declared ahead of the init call that runs it.
#![expect(dead_code, reason = "LedPath::start runs it")]

use super::pwm_slices::PwmSlices;
use super::wrap::Wrap;

/// Runs the check.
///
/// The wrap DREQs and the twin's alignment, the copy and its gap, and double
/// buffering. Takes the running slices and armed channels, so it can't run
/// before either. Nothing yet.
#[expect(
    clippy::missing_const_for_fn,
    reason = "the body reads hardware, phase 1"
)]
pub(super) fn run(_slices: &PwmSlices, _wrap: &Wrap) {}
