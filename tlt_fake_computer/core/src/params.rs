//! Build parameters read from the environment.
//!
//! The defaults live in `.cargo/config.toml` under `[env]`,
//! and a shell export of the same name overrides them for one build.
//! A value out of range fails the build, naming the parameter.
//!
//! For details, see `docs/09_reference/build_parameters.md`.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

use crate::time::BoundedUs;

/// Time between LED refresh ticks, from `LED_REFRESH_INTERVAL_US`.
///
/// Range: 2 ms (500 Hz) to 20 ms (50 Hz).
pub const LED_REFRESH_INTERVAL: BoundedUs<2_000, 20_000> = BoundedUs::new(
    parse_u16(env!("LED_REFRESH_INTERVAL_US")),
    "LED_REFRESH_INTERVAL_US must be 2000 to 20000",
);

/// Time from a press's arrival to the first tick it may use.
///
/// From `INPUT_PROCESSING_DELAY_US`.
///
/// Range: 1 ms, the budget for press planning, to one refresh interval.
pub const INPUT_PROCESSING_DELAY: BoundedUs<1_000, { LED_REFRESH_INTERVAL.us() }> = BoundedUs::new(
    parse_u16(env!("INPUT_PROCESSING_DELAY_US")),
    "INPUT_PROCESSING_DELAY_US must be 1000 to LED_REFRESH_INTERVAL_US",
);

// LED_BACKGROUND

/// Whether `CHAR` (`#`) turns the LED on (dark) or off (light).
pub const LED_BACKGROUND: Background = Background::parse(env!("LED_BACKGROUND"));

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
    /// The parameter's spelling, `dark` or `light` exactly, as a background.
    ///
    /// # Panics
    ///
    /// On anything else, which fails the build.
    const fn parse(s: &str) -> Self {
        match s.as_bytes() {
            b"dark" => Self::Dark,
            b"light" => Self::Light,
            _ => panic!("LED_BACKGROUND must be dark or light"),
        }
    }

    /// The parameter's spelling, for the `sys_config` line.
    pub const fn name(self) -> &'static str {
        match self {
            Self::Dark => "dark",
            Self::Light => "light",
        }
    }
}

// Private utility for compile-time parsing

/// Number parser: decimal digits to a `u16`.
///
/// A `_` is allowed as a separator.
///
/// # Panics
///
/// On any other character, on no digits, or past `u16::MAX`, each of which
/// fails the build.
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
        assert_eq!(Background::parse("dark"), Background::Dark);
        assert_eq!(Background::parse("light"), Background::Light);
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
        Background::parse("grey");
    }
}
