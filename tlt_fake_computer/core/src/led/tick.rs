//! Which named refresh tick and the tick time a press lands on, if any.
//!
//! Steps 6 and 7 of the arrival handler in
//! `docs/10_internals/rust_pwm_plan.md`, as a
//! pure function so the host tests cover the tick math, the late case, and
//! the wrap-during-handler case.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use core::num::NonZeroU16;

use crate::time::{Micros32, Span32};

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
///
/// The delay is at most one interval, as the build parameters bound it,
/// so a press is never planned past After.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Planner {
    /// The span between refresh ticks.
    interval: Span32,
    /// The span from a press's arrival to the first tick it may use.
    delay: Span32,
}

impl Planner {
    /// Constructs a new `Planner` from a refresh interval and processing delay.
    ///
    /// # Panics
    ///
    /// When the delay is longer than the interval; at compile time when
    /// built in a `const`.
    pub const fn new(interval: Span32, delay: Span32) -> Self {
        assert!(
            delay.us() <= interval.us(),
            "a processing delay longer than the refresh interval"
        );
        Self { interval, delay }
    }

    /// Returns the tick a press lands on, or that it missed.
    ///
    /// The tick is the first at or after the arrival plus the delay.
    /// Whether it's Next or After is counted from the Current interval's
    /// start, which the wrap stamp gives.
    ///
    /// Args:
    ///
    /// -   `arrival`: the `Keypress`'s arrival stamp
    /// -   `current_start`: the wrap stamp, the Current interval's start
    ///     time, taken when the LED slice's counter last wrapped
    ///
    /// A tick that has already happened, Current's or earlier, makes the
    /// press late; it carries no tick, as which one isn't computed.
    ///
    /// # Panics
    ///
    /// As `Micros32::at_or_before`: an arrival more than a minute from
    /// `current_start`.
    ///
    /// # Example
    ///
    /// Ticks every 10 ms with a 1 ms delay, and Current started at 100 ms:
    ///
    /// ```
    /// use tlt_fake_core::led::tick::{Plan, Planner};
    /// use tlt_fake_core::{Micros32, Span32};
    ///
    /// let planner = Planner::new(Span32::from_us(10_000), Span32::from_us(1_000));
    /// let current_start = Micros32::new(100_000);
    /// let plan = |arrival_us| planner.plan(Micros32::new(arrival_us), current_start);
    ///
    /// // 105 ms + 1 ms is before Next's tick at 110 ms
    /// assert_eq!(plan(105_000), Plan::Next(Micros32::new(110_000)));
    /// // 109 ms + 1 ms lands on Next's tick exactly, still Next
    /// assert_eq!(plan(109_000), Plan::Next(Micros32::new(110_000)));
    /// // A microsecond later misses Next, so After's tick at 120 ms
    /// assert_eq!(plan(109_001), Plan::After(Micros32::new(120_000)));
    /// // 99 ms + 1 ms is Current's tick, already happened
    /// assert_eq!(plan(99_000), Plan::Late);
    /// ```
    #[inline(always)]
    pub const fn plan(self, arrival: Micros32, current_start: Micros32) -> Plan {
        // Find press's desired time, compare with Current and Next to decide
        let desired = arrival.plus(self.delay);
        let next = current_start.plus(self.interval);
        if desired.at_or_before(current_start) {
            // Current's tick or an earlier one, which has gone
            Plan::Late
        } else if desired.at_or_before(next) {
            Plan::Next(next)
        } else {
            // The delay is at most an interval, so After is as far as it goes
            Plan::After(next.plus(self.interval))
        }
    }
}

/// Whether a wrap landed between two counter reads: a smaller second read.
///
/// The first read is settled, past 0, as its type says: at 0 the wrap has
/// happened but its copy and stamp may not have landed, so what's read
/// between the two counter reads could describe the old ticks.
/// `Arrival::settled_counter` spins past it.
#[inline(always)]
pub const fn wrapped_between(first: NonZeroU16, second: u16) -> bool {
    second < first.get()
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

    /// Ticks every 10 ms, a 1 ms delay.
    const PLANNER: Planner = Planner::new(Span32::from_us(10_000), Span32::from_us(1_000));

    /// Current's start at 100 ms, so Next's tick is at 110 ms.
    const CURRENT_START: Micros32 = Micros32::new(100_000);

    /// The plan for an arrival, against `CURRENT_START`.
    fn plan(arrival_us: u32) -> Plan {
        PLANNER.plan(Micros32::new(arrival_us), CURRENT_START)
    }

    #[test]
    fn next_when_the_delay_ends_before_the_next_tick() {
        assert_eq!(plan(105_000), Plan::Next(Micros32::new(110_000)));
    }

    #[test]
    fn next_when_the_delay_ends_on_the_next_tick() {
        assert_eq!(plan(109_000), Plan::Next(Micros32::new(110_000)));
    }

    #[test]
    fn after_when_the_delay_ends_past_the_next_tick() {
        assert_eq!(plan(109_001), Plan::After(Micros32::new(120_000)));
    }

    #[test]
    fn late_when_the_delay_ends_on_currents_tick() {
        assert_eq!(plan(99_000), Plan::Late);
    }

    #[test]
    fn late_when_the_delay_ends_before_currents_tick() {
        // The handler stalled past a wrap, so the arrival predates the stamp
        assert_eq!(plan(90_000), Plan::Late);
    }

    #[test]
    fn next_when_the_delay_ends_just_past_currents_tick() {
        assert_eq!(plan(99_001), Plan::Next(Micros32::new(110_000)));
    }

    /// Current's start 5 ms before the timer's low word rolls over.
    const ROLLOVER_START: Micros32 = Micros32::new(u32::MAX - 5_000);

    #[test]
    fn next_across_the_timer_rollover() {
        let arrival = ROLLOVER_START.plus(Span32::from_us(3_000));
        let next = ROLLOVER_START.plus(Span32::from_us(10_000));
        assert_eq!(PLANNER.plan(arrival, ROLLOVER_START), Plan::Next(next));
    }

    #[test]
    fn after_across_the_timer_rollover() {
        let arrival = ROLLOVER_START.plus(Span32::from_us(9_001));
        let after = ROLLOVER_START.plus(Span32::from_us(20_000));
        assert_eq!(PLANNER.plan(arrival, ROLLOVER_START), Plan::After(after));
    }

    #[test]
    fn a_delay_of_one_interval_still_plans_after_at_most() {
        let planner = Planner::new(Span32::from_us(10_000), Span32::from_us(10_000));
        // Just past Current's start, the delay ends just past Next's tick
        let arrival = CURRENT_START.plus(Span32::from_us(1));
        assert_eq!(
            planner.plan(arrival, CURRENT_START),
            Plan::After(Micros32::new(120_000))
        );
    }

    #[test]
    #[should_panic(expected = "longer than the refresh interval")]
    fn rejects_a_delay_longer_than_the_interval() {
        Planner::new(Span32::from_us(10_000), Span32::from_us(10_001));
    }

    /// A settled counter read, as `Arrival::settled_counter` returns one.
    const fn settled(counter: u16) -> NonZeroU16 {
        match NonZeroU16::new(counter) {
            Some(settled) => settled,
            None => panic!("a settled read is past 0"),
        }
    }

    #[test]
    fn a_wrap_between_reads_is_a_smaller_second_read() {
        assert!(wrapped_between(settled(9_000), 5));
        assert!(!wrapped_between(settled(5), 9_000));
        assert!(!wrapped_between(settled(5), 5));
    }
}
