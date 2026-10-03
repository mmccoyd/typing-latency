//! Build parameters, read from the environment at compile time.
//!
//! Names, ranges, and defaults are in
//! `docs/09_reference/build_parameters.md`.
//! The defaults live in `.cargo/config.toml` under `[env]`,
//! and a shell export of the same name overrides them for one build.
//! A value out of range fails the build, naming the parameter.

// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

/// Microseconds between LED refresh ticks.
pub const LED_REFRESH_INTERVAL_US: u32 = parse_u32(env!("LED_REFRESH_INTERVAL_US"));

/// Microseconds from a press's arrival to the first tick it may use.
pub const INPUT_PROCESSING_DELAY_US: u32 = parse_u32(env!("INPUT_PROCESSING_DELAY_US"));

/// Whether `#` turns the LED on (dark) or off (light).
pub const LED_BACKGROUND: Background = parse_background(env!("LED_BACKGROUND"));

/// The background: the LED's resting state, which decides how `CHAR`
/// and `BLANK` look.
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
            Background::Dark => "dark",
            Background::Light => "light",
        }
    }
}

// The reference page's ranges, checked once at compile time.
const _: () = assert!(
    LED_REFRESH_INTERVAL_US >= 2_000 && LED_REFRESH_INTERVAL_US <= 20_000,
    "LED_REFRESH_INTERVAL_US must be 2000 to 20000"
);
const _: () = assert!(
    INPUT_PROCESSING_DELAY_US >= 1_000 && INPUT_PROCESSING_DELAY_US <= LED_REFRESH_INTERVAL_US,
    "INPUT_PROCESSING_DELAY_US must be 1000 to LED_REFRESH_INTERVAL_US"
);

/// The number parser: decimal digits to a `u32`, with `_` allowed as
/// a separator. Anything else, or an empty string, fails the build.
pub const fn parse_u32(s: &str) -> u32 {
    let bytes = s.as_bytes();
    let mut value: u32 = 0;
    let mut digits = 0;
    let mut i = 0;
    while i < bytes.len() {
        let c = bytes[i];
        i += 1;
        if c == b'_' {
            continue;
        }
        assert!(c.is_ascii_digit(), "build parameter has a non-digit");
        value = value
            .checked_mul(10)
            .expect("build parameter overflows u32");
        value = value
            .checked_add((c - b'0') as u32)
            .expect("build parameter overflows u32");
        digits += 1;
    }
    assert!(digits > 0, "build parameter has no digits");
    value
}

/// The background parser: `dark` or `light`, exactly; anything else
/// fails the build.
pub const fn parse_background(s: &str) -> Background {
    if str_eq(s, "dark") {
        Background::Dark
    } else if str_eq(s, "light") {
        Background::Light
    } else {
        panic!("LED_BACKGROUND must be dark or light")
    }
}

// String equality, byte-wise, since `==` on `str` isn't const.
const fn str_eq(a: &str, b: &str) -> bool {
    let (a, b) = (a.as_bytes(), b.as_bytes());
    if a.len() != b.len() {
        return false;
    }
    let mut i = 0;
    while i < a.len() {
        if a[i] != b[i] {
            return false;
        }
        i += 1;
    }
    true
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn parses_plain_and_separated_decimals() {
        assert_eq!(parse_u32("10000"), 10_000);
        assert_eq!(parse_u32("10_000"), 10_000);
        assert_eq!(parse_u32("0"), 0);
    }

    #[test]
    fn parses_both_backgrounds() {
        assert_eq!(parse_background("dark"), Background::Dark);
        assert_eq!(parse_background("light"), Background::Light);
        assert_eq!(Background::Light.name(), "light");
    }

    #[test]
    #[should_panic(expected = "non-digit")]
    fn rejects_a_non_digit() {
        parse_u32("10ms");
    }

    #[test]
    #[should_panic(expected = "no digits")]
    fn rejects_an_empty_value() {
        parse_u32("");
    }

    #[test]
    #[should_panic(expected = "dark or light")]
    fn rejects_an_unknown_background() {
        parse_background("grey");
    }

    #[test]
    fn configured_values_are_in_range() {
        assert!((2_000..=20_000).contains(&LED_REFRESH_INTERVAL_US));
        assert!((1_000..=LED_REFRESH_INTERVAL_US).contains(&INPUT_PROCESSING_DELAY_US));
    }
}
