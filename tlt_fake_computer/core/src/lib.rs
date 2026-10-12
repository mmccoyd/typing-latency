//! Host-testable core of the fake computer firmware.
//!
//! Defines:
//!
//! -   Hardware-independent logic behind each unit of the binary:
//!     [`cdc`], [`led`], [`usb`], [`status`]
//! -   Types the binary units pass
//! -   Time as the timer's 32-bit word sees it: [`time`]
//! -   Build parameters: [`params`]
//!
//! Builds and tests on the host with no hardware dependencies.
//!
//! For where each module sits in the design,
//! see `docs/10_internals/code_layout.md`.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// no_std for the board, std under `cargo test-host`
#![cfg_attr(not(test), no_std)]
// Nothing in core touches hardware, so nothing needs `unsafe`
#![forbid(unsafe_code)]

pub mod cdc;
pub mod led;
pub mod params;
pub mod status;
pub mod time;
pub mod usb;

// The value types the units pass between them, at the root;
// each unit's logic stays in its module, which names the unit.
pub use led::press::{Key, Keypress, UsbReport};
pub use led::tick::Plan;
pub use time::{Micros32, Span32};
