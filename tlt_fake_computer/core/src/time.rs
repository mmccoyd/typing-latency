//! Time as 32-bit microseconds, because it's one load or DMA transfer.
//!
//! The fake's processing units see the timer's 32-bit low word.
//!
//! The 32-bit word rolls over every 71 minutes, so two stamps compare by
//! their distance, never by magnitude.
//! `Micros32` makes that the only comparison there is.
//! The log carries 64-bit times, widened from the low word by
//! Scribe, which knows the full clock.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

/// A 32-bit time: the timer's low word, microseconds since boot modulo 2³².
///
/// No `Ord`: compare with `at_or_before`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Micros32(u32);

impl Micros32 {
    /// The widest span two times on the press path can be apart: a minute.
    ///
    /// Arrival, the wrap, and Scribe see times within a few refresh intervals
    /// of each other, so anything wider is a stale or wrong stamp.
    /// Checked on every compare and widen; a panic for now.
    pub const MAX_SPAN_US: u32 = 60_000_000;

    /// A time from the raw timer word.
    pub const fn new(raw: u32) -> Self {
        Self(raw)
    }

    /// The raw word, for the DMA-written stamp and the register path.
    pub const fn raw(self) -> u32 {
        self.0
    }

    /// This time plus a span, wrapping.
    #[must_use]
    pub const fn plus(self, span: u32) -> Self {
        Self(self.0.wrapping_add(span))
    }

    /// The span from an earlier time to this one, wrapping.
    ///
    /// # Panics
    ///
    /// Past `Micros32::MAX_SPAN_US`, which includes `earlier` being later.
    pub const fn since(self, earlier: Self) -> u32 {
        let span = self.0.wrapping_sub(earlier.0);
        assert!(span <= Self::MAX_SPAN_US, "times more than a minute apart");
        span
    }

    /// Whether this time is at or before `other`.
    ///
    /// The wrapped distance read as signed, so either may be the later one.
    ///
    /// # Panics
    ///
    /// When they're more than `Micros32::MAX_SPAN_US` apart either way.
    pub const fn at_or_before(self, other: Self) -> bool {
        let ahead = other.0.wrapping_sub(self.0).cast_signed();
        assert!(
            ahead.unsigned_abs() <= Self::MAX_SPAN_US,
            "times more than a minute apart"
        );
        ahead >= 0
    }

    /// The full 64-bit time of a recent `Micros32`, given the clock now.
    ///
    /// Within `Micros32::MAX_SPAN_US` before now, the high word is now's, less
    /// one when the low word rolled over between.
    ///
    /// # Panics
    ///
    /// Otherwise, which includes a stamp later than now,
    /// and a stamp that implies a rollover before the clock started.
    pub const fn widen(self, now_us: u64) -> u64 {
        #[expect(clippy::cast_possible_truncation, reason = "the low word is the point")]
        let now_low = now_us as u32;
        let behind = now_low.wrapping_sub(self.0);
        assert!(
            behind <= Self::MAX_SPAN_US,
            "stamp not within a minute before now"
        );
        let high = if now_low < self.0 {
            // A rollover between the two needs a high word to take one from;
            // with none, the stamp can't be a real time from this clock
            (now_us >> 32)
                .checked_sub(1)
                .expect("stamp implies a rollover before the clock started")
        } else {
            now_us >> 32
        };
        (high << 32) | self.0 as u64
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn orders_across_a_rollover() {
        let before = Micros32::new(u32::MAX - 5);
        let after = before.plus(10);
        assert_eq!(after.raw(), 4);
        assert!(before.at_or_before(after));
        assert!(!after.at_or_before(before));
        assert_eq!(after.since(before), 10);
    }

    #[test]
    fn equal_times_are_at_or_before_each_other() {
        let t = Micros32::new(1_000);
        assert!(t.at_or_before(t));
    }

    #[test]
    fn a_minute_apart_is_allowed() {
        let t = Micros32::new(7);
        let later = t.plus(Micros32::MAX_SPAN_US);
        assert!(t.at_or_before(later));
        assert!(!later.at_or_before(t));
        assert_eq!(later.since(t), Micros32::MAX_SPAN_US);
    }

    #[test]
    #[should_panic(expected = "minute apart")]
    fn at_or_before_rejects_over_a_minute() {
        let t = Micros32::new(7);
        t.at_or_before(t.plus(Micros32::MAX_SPAN_US + 1));
    }

    #[test]
    #[should_panic(expected = "minute apart")]
    fn since_rejects_over_a_minute() {
        let t = Micros32::new(7);
        t.plus(Micros32::MAX_SPAN_US + 1).since(t);
    }

    #[test]
    #[should_panic(expected = "minute apart")]
    fn since_rejects_a_later_earlier() {
        let t = Micros32::new(7);
        t.since(t.plus(1));
    }

    /// A 64-bit clock reading from its high and low words.
    fn clock(high: u64, low: u32) -> u64 {
        (high << 32) | u64::from(low)
    }

    #[test]
    fn widens_within_the_same_high_word() {
        let now = clock(3, 50_000);
        assert_eq!(Micros32::new(40_000).widen(now), clock(3, 40_000));
    }

    #[test]
    fn widens_across_a_rollover() {
        let now = clock(3, 5);
        let stamp = Micros32::new(u32::MAX - 3);
        assert_eq!(stamp.widen(now), clock(2, u32::MAX - 3));
    }

    #[test]
    #[should_panic(expected = "before now")]
    fn widen_rejects_a_stamp_over_a_minute_old() {
        let now = clock(3, 70_000_000);
        Micros32::new(9_999_999).widen(now);
    }

    #[test]
    #[should_panic(expected = "before now")]
    fn widen_rejects_a_stamp_from_the_future() {
        let now = 30_000_000_u64;
        Micros32::new(30_000_001).widen(now);
    }

    #[test]
    #[should_panic(expected = "before the clock started")]
    fn widen_rejects_an_impossible_rollover() {
        let now = 5_u64;
        Micros32::new(u32::MAX - 3).widen(now);
    }
}
