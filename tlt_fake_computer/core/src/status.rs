//! The status LED's state: each interface's lifecycle, the boot flash, and
//! the color they add up to.
//!
//! `Status` holds a `Link` per interface and whether the boot flash is on,
//! and derives the color, so the LED can't disagree with the state.
//!
//! The device keeps the one `Status` behind a critical section and writes
//! the `NeoPixel` when the color changes.
//!
//! The spec is the Status LED and Booting sections of
//! `docs/09_reference/system.md`, with the lifecycles the links follow in
//! `hid.md` and `cdc.md`.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use crate::usb::{Interface, Link, Outcome};

/// What the status LED shows, highest priority first.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Color {
    /// Severely degraded: HID didn't open.
    Red,
    /// Degraded: CDC didn't open.
    Blue,
    /// Booting, for the boot flash.
    Green,
    /// Normal.
    Off,
}

/// The conditions the status LED reports, and the color they add up to.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Status {
    /// The HID interface's lifecycle; failed shows red.
    hid: Link,
    /// The CDC interface's lifecycle; failed shows blue.
    cdc: Link,
    /// Whether the boot flash is still on; shows green.
    booting: bool,
}

impl Status {
    /// Booting, with both interfaces waiting, as at power on.
    pub const fn new() -> Self {
        Self {
            hid: Link::new(Interface::Hid),
            cdc: Link::new(Interface::Cdc),
            booting: true,
        }
    }

    /// Ends the boot flash; `BOOT_FLASH` after power on.
    pub const fn boot_flash_done(&mut self) {
        self.booting = false;
    }

    /// Reports what happened to an interface; returns the log event's name,
    /// if the spec logs one, as `Link::observe` does.
    ///
    /// # Example
    ///
    /// A boot, then a tester whose CDC interface refuses DTR:
    ///
    /// ```
    /// use tlt_fake_core::status::{Color, Status};
    /// use tlt_fake_core::usb::{Interface, Outcome};
    ///
    /// let mut status = Status::new();
    /// assert_eq!(status.color(), Color::Green);
    /// status.boot_flash_done();
    /// assert_eq!(status.color(), Color::Off);
    ///
    /// assert_eq!(status.observe(Interface::Hid, Outcome::Opened), Some("hid_connect"));
    /// assert_eq!(status.observe(Interface::Cdc, Outcome::Stalled), Some("cdc_refused"));
    /// assert_eq!(status.color(), Color::Blue);
    ///
    /// // The detach logs HID's loss, not CDC's, and clears the blue
    /// assert_eq!(status.observe(Interface::Hid, Outcome::Detached), Some("hid_loss"));
    /// assert_eq!(status.observe(Interface::Cdc, Outcome::Detached), None);
    /// assert_eq!(status.color(), Color::Off);
    /// ```
    #[must_use = "a dropped name is an event missing from the log"]
    pub const fn observe(
        &mut self,
        interface: Interface,
        outcome: Outcome,
    ) -> Option<&'static str> {
        match interface {
            Interface::Hid => self.hid.observe(outcome),
            Interface::Cdc => self.cdc.observe(outcome),
        }
    }

    /// The color the LED shows: the highest-priority condition set, or off.
    pub const fn color(self) -> Color {
        if self.hid.is_failed() {
            Color::Red
        } else if self.cdc.is_failed() {
            Color::Blue
        } else if self.booting {
            Color::Green
        } else {
            Color::Off
        }
    }
}

impl Default for Status {
    fn default() -> Self {
        Self::new()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A status past the boot flash, both links as given.
    fn after_boot(hid: Outcome, cdc: Outcome) -> Status {
        let mut status = Status::new();
        status.boot_flash_done();
        let _ = status.observe(Interface::Hid, hid);
        let _ = status.observe(Interface::Cdc, cdc);
        status
    }

    #[test]
    fn red_outranks_blue_outranks_green() {
        let mut both_down = Status::new();
        let _ = both_down.observe(Interface::Hid, Outcome::TimedOut);
        let _ = both_down.observe(Interface::Cdc, Outcome::TimedOut);
        assert_eq!(both_down.color(), Color::Red, "red over blue over green");

        let mut cdc_down = Status::new();
        let _ = cdc_down.observe(Interface::Cdc, Outcome::ReadFailed);
        assert_eq!(cdc_down.color(), Color::Blue, "blue over green");

        assert_eq!(Status::new().color(), Color::Green);
    }

    #[test]
    fn off_is_the_normal_state() {
        assert_eq!(
            after_boot(Outcome::Opened, Outcome::Opened).color(),
            Color::Off
        );
        let mut waiting = Status::new();
        waiting.boot_flash_done();
        assert_eq!(
            waiting.color(),
            Color::Off,
            "nothing attached isn't an error"
        );
    }

    #[test]
    fn each_failure_shows_its_color() {
        assert_eq!(
            after_boot(Outcome::Stalled, Outcome::Opened).color(),
            Color::Red
        );
        assert_eq!(
            after_boot(Outcome::Opened, Outcome::TimedOut).color(),
            Color::Blue
        );
    }

    #[test]
    fn a_detach_clears_the_colors() {
        let mut status = after_boot(Outcome::Stalled, Outcome::Stalled);
        let _ = status.observe(Interface::Hid, Outcome::Detached);
        assert_eq!(status.color(), Color::Blue);
        let _ = status.observe(Interface::Cdc, Outcome::Detached);
        assert_eq!(status.color(), Color::Off);
    }
}
