//! Which named refresh tick and the tick time a press lands on, if any.
//!
//! Steps 6 and 7 of the arrival handler in
//! `docs/10_internals/rust_pwm_plan.md`, as a
//! pure function so the native tests cover the tick math, the late case, and
//! the wrap-during-handler case.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use super::time::Micros32;

/// The named tick, with its time, a press lands on, or that it missed.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Plan {
    /// The coming tick: which will next change the LED brightness.
    Next(Micros32),
    /// The tick time after Next. Next + refresh interval.
    After(Micros32),
    /// The press's tick had already happened: writes nothing, only logged.
    ///
    /// The late tick time isn't included, as it wasn't computed.
    Late,
}

impl Plan {
    /// The tick time the press was planned for, or `None` for a late press.
    pub const fn tick(self) -> Option<Micros32> {
        match self {
            Self::Next(tick) | Self::After(tick) => Some(tick),
            Self::Late => None,
        }
    }
}

/// Plans when a press changes the LED, for a refresh interval and delay.
///
/// Built once from the build parameters; tests can build it with any timing.
/// The spans are plain microseconds, as `Micros32::plus` takes them;
/// `Micros32` is for points in time.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Planner {
    /// Microseconds between refresh ticks.
    interval_us: u32,
    /// Microseconds from a press's arrival to the first tick it may use.
    delay_us: u32,
}

impl Planner {
    /// Constructs a new `Planner` from a refresh interval and processing delay.
    pub const fn new(interval_us: u32, delay_us: u32) -> Self {
        Self {
            interval_us,
            delay_us,
        }
    }

    /// Returns the tick an arrival time goes to given the last wrap time.
    ///
    /// Args:
    ///
    /// -   `arrival`: the `Keypress`'s arrival stamp
    /// -   `last_wrap`: the wrap stamp, the tick the LED currently shows
    ///     taken when the LED slice's counter last wrapped
    #[inline(always)]
    pub fn plan(self, _arrival: Micros32, _last_wrap: Micros32) -> Plan {
        todo!("tick decision, phase 1 second half")
    }
}

/// Whether a wrap landed between two counter reads: a smaller second read.
///
/// Assumes first isn't 0.
#[inline(always)]
pub const fn wrapped_between(first: u16, second: u16) -> bool {
    second < first
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_written_plan_has_its_tick_and_a_late_one_none() {
        let tick = Micros32::new(10_000);
        assert_eq!(Plan::Next(tick).tick(), Some(tick));
        assert_eq!(Plan::After(tick).tick(), Some(tick));
        assert_eq!(Plan::Late.tick(), None);
    }
}
