//! The system check: verifies the hardware facts the LED path builds on.
//!
//! Runs once before USB starts, in a debug build, with Scribe the only other
//! task up, and reports a bracket of `sys_check` lines. Stands in for Arrival
//! with synthetic presses through the real decision function and write path,
//! and sends one of those presses on through Scribe.
//! For the checks, their fields, and what they expect, see
//! `docs/10_internals/sys_check.md`.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// Declared ahead of the call that runs it.
#![expect(dead_code, reason = "LedPath::start runs it")]

use super::pwm_slices::PwmSlices;
use super::wrap::Wrap;

/// Runs the check.
///
/// Takes the running slices and armed channels, so it can't run before
/// either. Nothing yet.
// TODO: becomes `async` and is awaited from `main` after Scribe is spawned,
// when `start` is wired; see `docs/10_internals/sys_check.md`.
#[expect(
    clippy::missing_const_for_fn,
    reason = "the body reads hardware, phase 1"
)]
pub(super) fn run(_slices: &PwmSlices, _wrap: &Wrap) {}
