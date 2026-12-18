// Keys we type and how much they move the cursor.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_KEY_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_KEY_H_

#include <cstdint>
#include <expected>

namespace typing_latency_tester {

/// Key that is typed with modifiers. Such as 'a', shifted 'a', or Backspace.
///
/// Matches TinyUSB's use in <class/hid/hid.h>, and USB's:
/// a uint8 for the active modifiers and one for the keycode.
struct Key {
  /// Bit mask of R/L Gui/Alt/Shift/Ctrl.
  uint8_t modifier = 0;
  /// HID_KEY_XXX code.
  uint8_t keycode = 0;
};

namespace key {

/// Modifier bit for left shift, the only modifier the tester sends.
///
/// Equal to TinyUSB's `KEYBOARD_MODIFIER_LEFTSHIFT`, checked in `key.cpp`,
/// so this header doesn't need the HID header.
constexpr uint8_t kLeftShift = 0x02;

}  // namespace key

/// Returns Key for keycode with no modifiers.
[[nodiscard]] constexpr Key Base(uint8_t keycode) {
  return {.modifier = 0, .keycode = keycode};
}

/// Returns Key for keycode with left shift.
[[nodiscard]] constexpr Key Shift(uint8_t keycode) {
  return {.modifier = key::kLeftShift, .keycode = keycode};
}

namespace key {

/// The key isn't one the cursor model covers.
struct NotModeled {};

/// Returns the cursor position change from typing Key: -1 or 1.
///
/// Fails for a key that isn't modeled.
/// For testing code, to verify a pattern is internally consistent.
///
/// For a simple model of the screen and a simple subset of Keys.
///
/// The goal is to know how the cursor position has changed,
/// for consistency checks of repeatable pattern application.
/// The goal doesn't include modeling the new text on screen.
///
/// We only model these keys and the cursor motions they create.
///  -   Printable non-space keys: a .. z, 1 .. 0, '-' .. '/': +1
///  -   Their shifted versions: +1
///  -   Space: +1 (unshifted only)
///  -   Backspace: -1
[[nodiscard]] std::expected<int, NotModeled> GetDelta(Key key);

/// Returns whether the tester is allowed to type the key.
///
/// Letters, numbers, and symbols are allowed bare or with left Shift.
/// Backspace and Space are only allowed unshifted.
/// Left shift is the only allowed modifier.
[[nodiscard]] bool IsAllowed(Key key);

}  // namespace key
}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_KEY_H_
