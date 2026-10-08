//! HID keypress to LED brightness change core logic.
//!
//! Use by the binary's `led` module roughly follows:
//!
//! -   The [`tick::Planner`] is created from a delay and a refresh interval.
//! -   Whether a USB key press is new is checked with [`press::new_press`].
//! -   Updating the LED is helped by [`tick::wrapped_between`].
//! -   A [`tick::Plan`] is created from
//!     a press arrival time and a last LED wrap time, using the planner.
//! -   A [`press::Keypress`] bundles a [`press::Key`], arrival time,
//!     [`tick::Plan`], and USB source.
//! -   The [`scribe::Scribe`] determines how each [`press::Keypress`]
//!     is described in the log.
//!
//! Supporting type:
//!
//! -   [`time::Micros32`] for the press arrival and LED wrap times.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

pub mod press;
pub mod scribe;
pub mod tick;
pub mod time;
