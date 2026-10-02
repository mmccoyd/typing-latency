//! Host-testable core of the fake computer firmware.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// no_std for the board, std under `cargo test-host`
#![cfg_attr(not(test), no_std)]

// Placeholder for the host-testable tick and decision logic
// that the architecture design fills in.
// It exists so the firmware links this crate and the host-test path runs.
pub const fn placeholder() -> u32 {
    1
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn placeholder_returns_one() {
        assert_eq!(placeholder(), 1);
    }
}
