//! One USB interface's lifecycle, HID's or CDC's, as the bus task sees it.
//!
//! The spec is the Connection lifecycle in `docs/09_reference/hid.md` and
//! the CDC lifecycle in `cdc.md`: the same shape, with one event more for
//! CDC, a read error that drops the interface.
//!
//! The device's bus task opens each interface under its connect timeout
//! and reports what happened as an `Outcome`.
//!
//! `Link` keeps whether the interface opened, so a loss is logged only if
//! it had, and spells the log event the spec gives each outcome.
//!
//! Whether a failed link shows on the status LED is `status.rs`'s rule.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

/// A USB interface the fake opens on the tester.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Interface {
    /// The keyboard, read by Arrival.
    Hid,
    /// The results stream, forwarded to the UART.
    Cdc,
}

/// What happened to an interface, as the bus task saw it.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Outcome {
    /// The open's requests were accepted.
    Opened,
    /// A request the open depends on stalled.
    Stalled,
    /// The connect timeout passed before the open finished.
    TimedOut,
    /// A read failed, so the interface was dropped. CDC only: the fake
    /// reads HID in Arrival, where nothing is reported.
    ReadFailed,
    /// The tester detached.
    Detached,
}

/// Where an interface's lifecycle stands.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum State {
    /// Attached, or nothing attached, with the open not yet decided.
    Waiting,
    /// The open succeeded; a detach from here is a loss.
    Open,
    /// The open stalled or timed out, or a read failed.
    Failed,
}

/// One interface's lifecycle: whether it opened, and what each outcome logs.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Link {
    /// Which interface, for the log event's prefix.
    interface: Interface,
    /// Where its lifecycle stands.
    state: State,
}

impl Link {
    /// A link waiting for its open, as at boot and after a detach.
    pub const fn new(interface: Interface) -> Self {
        Self {
            interface,
            state: State::Waiting,
        }
    }

    /// Applies what happened and returns the log event's name, if the spec
    /// logs one.
    ///
    /// A detach logs a loss only if the interface had opened; every other
    /// outcome logs.
    ///
    /// # Panics
    ///
    /// In a debug build, on a HID link with `ReadFailed`, as `Self::log_name`.
    ///
    /// # Example
    ///
    /// ```
    /// use tlt_fake_core::usb::{Interface, Link, Outcome};
    ///
    /// let mut hid = Link::new(Interface::Hid);
    /// assert_eq!(hid.observe(Outcome::Opened), Some("hid_connect"));
    /// assert_eq!(hid.observe(Outcome::Detached), Some("hid_loss"));
    /// // Detached again, never having reopened: nothing to lose
    /// assert_eq!(hid.observe(Outcome::Detached), None);
    /// ```
    #[must_use = "a dropped name is an event missing from the log"]
    pub const fn observe(&mut self, outcome: Outcome) -> Option<&'static str> {
        // Loss is the one outcome whose log depends on the state; the rest log by table
        let (state, logged) = match outcome {
            Outcome::Opened => (State::Open, true),
            Outcome::Stalled | Outcome::TimedOut | Outcome::ReadFailed => (State::Failed, true),
            Outcome::Detached => (State::Waiting, matches!(self.state, State::Open)),
        };
        self.state = state;
        if logged {
            Some(Self::log_name(self.interface, outcome))
        } else {
            None
        }
    }

    /// Whether the open failed, which the status LED shows.
    pub const fn is_failed(self) -> bool {
        matches!(self.state, State::Failed)
    }

    /// The spec's spelling of each event: the interface, then what happened.
    ///
    /// `swd_log.md` lists them. The spec has no `hid_loss_error`, since the
    /// fake reads HID in Arrival.
    ///
    /// # Panics
    ///
    /// In a debug build, on HID with `ReadFailed`.
    const fn log_name(interface: Interface, outcome: Outcome) -> &'static str {
        debug_assert!(
            !matches!((interface, outcome), (Interface::Hid, Outcome::ReadFailed)),
            "HID has no read to fail"
        );
        match (interface, outcome) {
            (Interface::Hid, Outcome::Opened) => "hid_connect",
            (Interface::Hid, Outcome::Stalled) => "hid_refused",
            (Interface::Hid, Outcome::TimedOut) => "hid_none",
            (Interface::Hid, Outcome::ReadFailed) => "hid_loss_error",
            (Interface::Hid, Outcome::Detached) => "hid_loss",
            (Interface::Cdc, Outcome::Opened) => "cdc_connect",
            (Interface::Cdc, Outcome::Stalled) => "cdc_refused",
            (Interface::Cdc, Outcome::TimedOut) => "cdc_none",
            (Interface::Cdc, Outcome::ReadFailed) => "cdc_loss_error",
            (Interface::Cdc, Outcome::Detached) => "cdc_loss",
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// The HID lifecycle list in `hid.md`, one row per bullet.
    #[test]
    fn hid_lifecycle_logs_as_the_spec_lists() {
        let mut hid = Link::new(Interface::Hid);
        assert!(
            !hid.is_failed(),
            "waiting with nothing attached isn't an error"
        );

        assert_eq!(hid.observe(Outcome::Opened), Some("hid_connect"));
        assert!(!hid.is_failed());

        assert_eq!(hid.observe(Outcome::Detached), Some("hid_loss"));
        assert!(!hid.is_failed(), "a detach clears red");

        assert_eq!(hid.observe(Outcome::Stalled), Some("hid_refused"));
        assert!(hid.is_failed());

        assert_eq!(
            hid.observe(Outcome::Detached),
            None,
            "loss only if it had opened"
        );
        assert_eq!(hid.observe(Outcome::TimedOut), Some("hid_none"));
        assert!(hid.is_failed());
    }

    /// The CDC lifecycle list in `cdc.md`, with its read error.
    #[test]
    fn cdc_lifecycle_logs_as_the_spec_lists() {
        let mut cdc = Link::new(Interface::Cdc);
        assert_eq!(cdc.observe(Outcome::Opened), Some("cdc_connect"));
        assert_eq!(cdc.observe(Outcome::ReadFailed), Some("cdc_loss_error"));
        assert!(cdc.is_failed());

        assert_eq!(
            cdc.observe(Outcome::Detached),
            None,
            "the read error already dropped it"
        );
        assert_eq!(cdc.observe(Outcome::Stalled), Some("cdc_refused"));
        assert_eq!(cdc.observe(Outcome::Detached), None);
        assert_eq!(cdc.observe(Outcome::TimedOut), Some("cdc_none"));
        assert_eq!(cdc.observe(Outcome::Opened), Some("cdc_connect"));
        assert_eq!(cdc.observe(Outcome::Detached), Some("cdc_loss"));
    }

    #[test]
    fn a_reattach_restarts_from_waiting() {
        let mut hid = Link::new(Interface::Hid);
        let _ = hid.observe(Outcome::TimedOut);
        let _ = hid.observe(Outcome::Detached);
        assert_eq!(hid, Link::new(Interface::Hid));
    }
}
