//! The tick decision: which refresh tick a press lands on, if any.
//!
//! Steps 5 and 6 of the arrival handler in
//! `docs/10_internals/rust_pwm_plan.md`, as a
//! pure function so the native tests cover the tick math, the late case, and
//! the wrap-during-handler case.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use crate::time::Micros32;

/// A plan: the tick a press lands on, or that it missed.
///
/// Next and After are named for where the press value is held.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Plan {
    /// The coming tick: write the register and the held word.
    Next(Micros32),
    /// The tick after: write the held word only.
    After(Micros32),
    /// The press's tick has already happened: write nothing, log it.
    Late(Micros32),
}

impl Plan {
    /// The tick the press was planned for, written or not.
    pub const fn tick(self) -> Micros32 {
        match self {
            Self::Next(tick) | Self::After(tick) | Self::Late(tick) => tick,
        }
    }
}

/// The planner: the fixed timing every press is planned with.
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
    /// A planner for a refresh interval and a processing delay.
    pub const fn new(interval_us: u32, delay_us: u32) -> Self {
        Planner {
            interval_us,
            delay_us,
        }
    }

    /// The decision: the tick a press lands on.
    ///
    /// Args:
    ///
    /// -   `arrival`: the `Keypress`'s arrival stamp
    /// -   `last_wrap`: the wrap stamp, Now's tick time,
    ///     taken when the LED slice's counter last wrapped
    pub fn plan(self, _arrival: Micros32, _last_wrap: Micros32) -> Plan {
        todo!("tick decision, phase 1 second half")
    }
}

/// Whether a wrap landed between two counter reads: a smaller second read.
///
/// Step 5 spins until the counter is past 0, so the first read is never 0
/// and a wrap always leaves the second read smaller.
/// Missing a wrap would take a whole refresh interval, 2 ms at least,
/// between reads a few microseconds apart.
pub const fn wrapped_between(first: u16, second: u16) -> bool {
    second < first
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn every_plan_has_its_tick() {
        let tick = Micros32::new(10_000);
        assert_eq!(Plan::Next(tick).tick(), tick);
        assert_eq!(Plan::After(tick).tick(), tick);
        assert_eq!(Plan::Late(tick).tick(), tick);
    }
}
