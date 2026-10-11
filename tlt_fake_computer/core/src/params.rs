//! Build parameters read from the environment.
//!
//! The defaults live in `.cargo/config.toml` under `[env]`,
//! and a shell export of the same name overrides them for one build.
//! A value out of range fails the build, naming the parameter.
//!
//! For details, see `docs/09_reference/build_parameters.md`.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use crate::time::Span32;

/// Time between LED refresh ticks, from `LED_REFRESH_INTERVAL_US`.
///
/// Range: 2 ms (500 Hz) to 20 ms (50 Hz).
pub const LED_REFRESH_INTERVAL: BoundedUs<2_000, 20_000> = BoundedUs::new(
    env!("LED_REFRESH_INTERVAL_US"),
    "LED_REFRESH_INTERVAL_US must be 2000 to 20000",
);

/// Time from a press's arrival to the first tick it may use.
///
/// From `INPUT_PROCESSING_DELAY_US`.
///
/// Range: 1 ms, the budget for press planning, to one refresh interval.
pub const INPUT_PROCESSING_DELAY: BoundedUs<1_000, { LED_REFRESH_INTERVAL.us() }> = BoundedUs::new(
    env!("INPUT_PROCESSING_DELAY_US"),
    "INPUT_PROCESSING_DELAY_US must be 1000 to LED_REFRESH_INTERVAL_US",
);

/// A build parameter in microseconds, range-checked against `MIN..=MAX` when built.
///
/// A `u16`: 65 ms covers any interval or delay, and the PWM slice's TOP,
/// the interval less one, is a 16-bit register.
#[derive(Clone, Copy, Debug)]
pub struct BoundedUs<const MIN: u16, const MAX: u16>(u16);

impl<const MIN: u16, const MAX: u16> BoundedUs<MIN, MAX> {
    /// The smallest allowed value.
    pub const MIN_US: u16 = MIN;

    /// The largest allowed value.
    pub const MAX_US: u16 = MAX;

    /// Parses a parameter and checks it against the type's range.
    ///
    /// Out of range fails the build with `out_of_range`,
    /// since a const panic can't format the bounds in.
    const fn new(raw: &str, out_of_range: &str) -> Self {
        let us = parse_u16(raw);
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

// LED_BACKGROUND

/// Whether `CHAR` (`#`) turns the LED on (dark) or off (light).
pub const LED_BACKGROUND: Background = parse_background(env!("LED_BACKGROUND"));

/// The background: the LED's resting state.
///
/// It decides which pin level `CHAR` and `BLANK` each get.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Background {
    /// `BLANK` is off, `CHAR` is on.
    Dark,
    /// `BLANK` is on, `CHAR` is off.
    Light,
}

impl Background {
    /// The parameter's spelling, for the `sys_config` line.
    pub const fn name(self) -> &'static str {
        match self {
            Self::Dark => "dark",
            Self::Light => "light",
        }
    }
}

// Private utilities for compile-time parsing

/// Number parser: decimal digits to a `u16`.
///
/// A `_` is allowed as a separator. Anything else, or an empty string, fails
/// the build.
const fn parse_u16(s: &str) -> u16 {
    let mut rest = s.as_bytes();
    let mut value: u16 = 0;
    let mut any_digit = false;
    while let [c, tail @ ..] = rest {
        rest = tail;
        if *c == b'_' {
            continue;
        }
        // The digit's value, which only a digit has
        let digit = match c.checked_sub(b'0') {
            Some(d) if d < 10 => d,
            _ => panic!("build parameter has a non-digit"),
        };
        value = value
            .checked_mul(10)
            .expect("build parameter overflows u16");
        value = value
            .checked_add(digit as u16)
            .expect("build parameter overflows u16");
        any_digit = true;
    }
    assert!(any_digit, "build parameter has no digits");
    value
}

/// Background parser: `dark` or `light`, exactly.
///
/// Anything else fails the build.
const fn parse_background(s: &str) -> Background {
    if str_eq(s, "dark") {
        Background::Dark
    } else if str_eq(s, "light") {
        Background::Light
    } else {
        panic!("LED_BACKGROUND must be dark or light")
    }
}

/// String equality, byte-wise, since `==` on `str` isn't const.
const fn str_eq(a: &str, b: &str) -> bool {
    let (mut a, mut b) = (a.as_bytes(), b.as_bytes());
    // Walk both while both have a byte; equal strings run out together
    while let ([x, xs @ ..], [y, ys @ ..]) = (a, b) {
        if *x != *y {
            return false;
        }
        (a, b) = (xs, ys);
    }
    a.is_empty() && b.is_empty()
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn parses_plain_and_separated_decimals() {
        assert_eq!(parse_u16("10000"), 10_000);
        assert_eq!(parse_u16("10_000"), 10_000);
        assert_eq!(parse_u16("0"), 0);
    }

    #[test]
    fn parses_both_backgrounds() {
        assert_eq!(parse_background("dark"), Background::Dark);
        assert_eq!(parse_background("light"), Background::Light);
        assert_eq!(Background::Light.name(), "light");
    }

    #[test]
    fn parses_up_to_the_u16_limit() {
        assert_eq!(parse_u16("65535"), u16::MAX);
    }

    #[test]
    #[should_panic(expected = "overflows")]
    fn rejects_one_past_the_u16_limit() {
        parse_u16("65536");
    }

    #[test]
    #[should_panic(expected = "non-digit")]
    fn rejects_a_non_digit() {
        parse_u16("10ms");
    }

    #[test]
    #[should_panic(expected = "no digits")]
    fn rejects_an_empty_value() {
        parse_u16("");
    }

    #[test]
    #[should_panic(expected = "dark or light")]
    fn rejects_an_unknown_background() {
        parse_background("grey");
    }

    #[test]
    #[should_panic(expected = "X must be 1 to 10")]
    fn rejects_an_out_of_range_value() {
        BoundedUs::<1, 10>::new("11", "X must be 1 to 10");
    }
}
