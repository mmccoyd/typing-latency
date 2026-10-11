//! HID keypress to LED brightness change core logic.
//!
//! Use by the binary's `led` module roughly follows:
//!
//! -   The [`tick::Planner`] is created from a delay and a refresh interval.
//! -   Whether a USB key press is new is [`press::PriorKey`]'s call, from
//!     the key it holds between reports.
//! -   Updating the LED is helped by [`tick::wrapped_between`].
//! -   A [`tick::Plan`] is created from
//!     a press arrival time and a last LED wrap time, using the planner.
//! -   A [`press::Keypress`] bundles a [`press::Key`], arrival time,
//!     [`tick::Plan`], and USB source.
//! -   The [`scribe::Scribe`] determines how each [`press::Keypress`]
//!     is described in the log.
//!
//! Times are the timer's low word, [`crate::time::Micros32`], and the spans
//! between them [`crate::time::Span32`].

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

pub mod press;
pub mod scribe;
pub mod tick;
