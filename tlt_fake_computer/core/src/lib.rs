//! Host-testable core of the fake computer firmware.
//!
//! Defines:
//!
//! -   The build parameters
//! -   The value types the units pass between them
//! -   The pure logic behind each unit
//!
//! These build and test on the host, with no hardware dependencies,
//! and build for the board.
//!
//! For where each module sits in the design,
//! see `docs/10_internals/code_layout.md`.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// no_std for the board, std under `cargo test-host`
#![cfg_attr(not(test), no_std)]

pub mod params;
pub mod pre_start;
pub mod press;
pub mod scribe;
pub mod tick;
pub mod time;

// The value types the units pass between them, at the root;
// each unit's logic stays in its module, which names the unit.
pub use press::{Key, Keypress, UsbReport};
pub use tick::Plan;
pub use time::Micros32;
