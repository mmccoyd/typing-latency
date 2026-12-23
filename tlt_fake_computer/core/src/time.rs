//! Time as the timer's 32-bit word sees it: points, and the spans between them.
//!
//! The fake's handlers and DMA channels see the timer's 32-bit low word,
//! to use just one load or DMA transfer.
//!
//! The word rolls over every 71 minutes, so two stamps compare by
//! their distance, never by magnitude.
//!
//! -   `Micros32` makes that the only comparison there is.
//! -   `Span32` is the distance, bounded to a minute.
//! -   `BoundedUs` is a span with bounds in its type, for the build parameters.
//!
//! The log carries 64-bit times, widened from the low word by
//! Scribe, which knows the full clock.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

/// The timer's low word, microseconds since boot modulo 2³².
///
/// No `Ord`: compare with `at_or_before`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Micros32(u32);

impl Micros32 {
    /// A time from the raw timer word.
    #[inline(always)]
    pub const fn new(raw: u32) -> Self {
        Self(raw)
    }

    /// The raw word, for the DMA-written stamp and the register path.
    pub const fn raw(self) -> u32 {
        self.0
    }

    /// This time plus a span, wrapping.
    #[must_use]
    #[inline(always)]
    pub const fn plus(self, span: Span32) -> Self {
        Self(self.0.wrapping_add(span.0))
    }

    /// Span from an earlier time to this one, wrapping.
    ///
    /// # Panics
    ///
    /// Past `Span32::MAX`, which includes `earlier` being later.
    pub const fn since(self, earlier: Self) -> Span32 {
        let span = self.0.wrapping_sub(earlier.0);
        assert!(span <= Span32::MAX.0, "times more than a minute apart");
        Span32(span)
    }

    /// Whether this time is at or before `other`.
    ///
    /// The wrapped distance read as signed, so either may be the later one.
    ///
    /// # Panics
    ///
    /// When they're more than `Span32::MAX` apart either way.
    #[inline(always)]
    pub const fn at_or_before(self, other: Self) -> bool {
        let ahead = other.0.wrapping_sub(self.0).cast_signed();
        assert!(
            ahead.unsigned_abs() <= Span32::MAX.0,
            "times more than a minute apart"
        );
        ahead >= 0
    }

    /// Where this time falls in a cycle of `interval`: the span since the
    /// last multiple of it.
    ///
    /// Multiples are counted from the word's zero, so the phase shifts at a
    /// rollover; the slices are aligned and check 2 reads the offset at boot.
    ///
    /// # Panics
    ///
    /// On a zero interval.
    pub const fn phase_in(self, interval: Span32) -> Span32 {
        match self.0.checked_rem(interval.0) {
            Some(us) => Span32(us),
            None => panic!("a phase in a zero interval"),
        }
    }

    /// The low word of a full 64-bit time, which `widen` gets back.
    pub const fn low_word(time_us: u64) -> Self {
        #[expect(clippy::cast_possible_truncation, reason = "the low word is the point")]
        Self(time_us as u32)
    }

    /// Full 64-bit time of a recent `Micros32`, given the clock now.
    ///
    /// Within `Span32::MAX` before now, the high word is now's, less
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
            behind <= Span32::MAX.0,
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

/// A span between two times on the press path, in microseconds, at most a minute.
///
/// Arrival, the wrap, and Scribe see times within a few refresh intervals
/// of each other, so anything wider is a stale or wrong stamp;
/// `Micros32` checks the bound on every compare and widen.
/// Spans compare by magnitude, so `Ord` is derived.
#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub struct Span32(u32);

impl Span32 {
    /// No span.
    pub const ZERO: Self = Self(0);

    /// The widest span: a minute.
    pub const MAX: Self = Self(60_000_000);

    /// A span from a count of microseconds.
    ///
    /// # Panics
    ///
    /// Past `Span32::MAX`; at compile time when built in a `const`.
    pub const fn from_us(us: u32) -> Self {
        assert!(us <= Self::MAX.0, "span more than a minute");
        Self(us)
    }

    /// The span in microseconds, for a log field or a timer.
    pub const fn us(self) -> u32 {
        self.0
    }

    /// The sum of two spans.
    ///
    /// # Panics
    ///
    /// Past `Span32::MAX`.
    #[must_use]
    pub const fn plus(self, other: Self) -> Self {
        Self::from_us(self.0.saturating_add(other.0))
    }

    /// This span less a shorter one.
    ///
    /// # Panics
    ///
    /// When `other` is the longer.
    #[must_use]
    pub const fn minus(self, other: Self) -> Self {
        // No bound check: the result is at most this span
        match self.0.checked_sub(other.0) {
            Some(us) => Self(us),
            None => panic!("a span taken from a shorter one"),
        }
    }

    /// This span repeated.
    ///
    /// # Panics
    ///
    /// Past `Span32::MAX`.
    #[must_use]
    pub const fn times(self, count: u32) -> Self {
        Self::from_us(self.0.saturating_mul(count))
    }
}

/// A span with its range in the type, checked against `MIN..=MAX` when built.
///
/// The build parameters' type, so an out-of-range value fails the build.
/// A `u16`: 65 ms covers any interval or delay, and the PWM slice's TOP,
/// the interval less one, is a 16-bit register.
#[derive(Clone, Copy, Debug)]
pub struct BoundedUs<const MIN: u16, const MAX: u16>(u16);

impl<const MIN: u16, const MAX: u16> BoundedUs<MIN, MAX> {
    /// The smallest allowed value.
    pub const MIN_US: u16 = MIN;

    /// The largest allowed value.
    pub const MAX_US: u16 = MAX;

    /// Checks a value against the type's range.
    ///
    /// # Panics
    ///
    /// Out of range, with `out_of_range` as the message, which fails the
    /// build when built in a `const`; a const panic can't format the bounds
    /// in.
    pub(crate) const fn new(us: u16, out_of_range: &str) -> Self {
        assert!((MIN <= us && us <= MAX), "{}", out_of_range);
        Self(us)
    }

    /// The configured value.
    pub const fn us(self) -> u16 {
        self.0
    }

    /// The configured value as a span.
    pub const fn span(self) -> Span32 {
        Span32::from_us(self.0 as u32)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn orders_across_a_rollover() {
        let before = Micros32::new(u32::MAX - 5);
        let after = before.plus(Span32::from_us(10));
        assert_eq!(after.raw(), 4);
        assert!(before.at_or_before(after));
        assert!(!after.at_or_before(before));
        assert_eq!(after.since(before), Span32::from_us(10));
    }

    #[test]
    fn equal_times_are_at_or_before_each_other() {
        let t = Micros32::new(1_000);
        assert!(t.at_or_before(t));
    }

    #[test]
    fn a_minute_apart_is_allowed() {
        let t = Micros32::new(7);
        let later = t.plus(Span32::MAX);
        assert!(t.at_or_before(later));
        assert!(!later.at_or_before(t));
        assert_eq!(later.since(t), Span32::MAX);
    }

    #[test]
    #[should_panic(expected = "minute apart")]
    fn at_or_before_rejects_over_a_minute() {
        let t = Micros32::new(7);
        t.at_or_before(t.plus(Span32::MAX).plus(Span32::from_us(1)));
    }

    #[test]
    #[should_panic(expected = "minute apart")]
    fn since_rejects_over_a_minute() {
        let t = Micros32::new(7);
        t.plus(Span32::MAX).plus(Span32::from_us(1)).since(t);
    }

    #[test]
    #[should_panic(expected = "minute apart")]
    fn since_rejects_a_later_earlier() {
        let t = Micros32::new(7);
        t.since(t.plus(Span32::from_us(1)));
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

    #[test]
    fn phase_is_the_span_since_the_last_multiple() {
        let interval = Span32::from_us(10_000);
        assert_eq!(
            Micros32::new(100_007).phase_in(interval),
            Span32::from_us(7)
        );
        assert_eq!(Micros32::new(100_000).phase_in(interval), Span32::ZERO);
    }

    #[test]
    #[should_panic(expected = "zero interval")]
    fn phase_rejects_a_zero_interval() {
        Micros32::new(7).phase_in(Span32::ZERO);
    }

    #[test]
    fn low_word_is_what_widen_gets_back() {
        let now = clock(3, 40_000);
        assert_eq!(Micros32::low_word(now), Micros32::new(40_000));
        assert_eq!(Micros32::low_word(now).widen(now), now);
    }

    #[test]
    fn spans_add_subtract_and_repeat() {
        let interval = Span32::from_us(10_000);
        let delay = Span32::from_us(1_000);
        assert_eq!(interval.plus(delay), Span32::from_us(11_000));
        assert_eq!(interval.minus(delay), Span32::from_us(9_000));
        assert_eq!(interval.times(3), Span32::from_us(30_000));
        assert_eq!(interval.minus(interval), Span32::from_us(0));
    }

    #[test]
    fn spans_order_by_length() {
        assert!(Span32::from_us(1) < Span32::from_us(2));
        assert_eq!(
            Span32::from_us(1).max(Span32::from_us(2)),
            Span32::from_us(2)
        );
    }

    #[test]
    fn a_minute_is_the_widest_span() {
        assert_eq!(Span32::from_us(60_000_000), Span32::MAX);
    }

    #[test]
    #[should_panic(expected = "more than a minute")]
    fn from_us_rejects_over_a_minute() {
        Span32::from_us(60_000_001);
    }

    #[test]
    #[should_panic(expected = "more than a minute")]
    fn plus_rejects_a_sum_over_a_minute() {
        let _ = Span32::MAX.plus(Span32::from_us(1));
    }

    #[test]
    #[should_panic(expected = "more than a minute")]
    fn times_rejects_a_product_over_a_minute() {
        let _ = Span32::from_us(30_000_001).times(2);
    }

    #[test]
    #[should_panic(expected = "shorter one")]
    fn minus_rejects_a_longer_subtrahend() {
        let _ = Span32::from_us(1).minus(Span32::from_us(2));
    }

    #[test]
    fn a_bounded_value_is_a_span() {
        let bounded = BoundedUs::<1, 10>::new(7, "X must be 1 to 10");
        assert_eq!(bounded.us(), 7);
        assert_eq!(bounded.span(), Span32::from_us(7));
    }

    #[test]
    #[should_panic(expected = "X must be 1 to 10")]
    fn rejects_an_out_of_range_value() {
        BoundedUs::<1, 10>::new(11, "X must be 1 to 10");
    }
}
