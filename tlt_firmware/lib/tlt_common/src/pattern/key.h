// Keys we type and how much they move the cursor.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_KEY_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_KEY_H_

#include <cstdint>
#include <expected>
#include <vector>

namespace typing_latency_tester {

/// Key that is typed with modifiers. Such a 'a', shifted 'a', or left arrow.
///
/// Matching TinyUSB use in <class/hid/hid.h>, and USB use.
/// Uses uint8 for the active modifiers and for each keycode,
struct Key {
  Key(uint8_t modifier, uint8_t keycode)
      : modifier(modifier), keycode(keycode) {}
  uint8_t modifier = 0;  /// Bit mask of R/L Gui/Alt/Shift/Ctrl
  uint8_t keycode = 0;   /// HID_KEY_XXX code
};

/// Sequence of keys.
//
// Using a std::vector for ease of creation. Likely const static anyway.
using KeySeq = std::vector<Key>;

/// Returns Key for keycode with no modifiers.
[[nodiscard]] Key Base(uint8_t keycode);

/// Returns Key for keycode with left shift.
[[nodiscard]] Key Shift(uint8_t keycode);

/// Return the cursor position change from typing Key(s): -n, 0, n.
//
// For a simple model of the screen and a simple subset of Keys.
//
// The goal is to know how the cursor position has changed,
// for consistency checks of repeatable pattern application.
// The goal doesn't include modeling the new text on screen.
//
// We only model these keys and the cursor motions they create.
//  -   Printable keys a .. z, 1 .. 0, ' ' .. '/': +1
//  -   Their shifted versions.
//  -   Left arrow, -1
//  -   Backspace, -1
//  -   Delete, 0
//  -   Right arrow, +1
//
// No other keys are modeled, including up/down, tab, shift, and escape.
namespace key {

/// The key isn't one the cursor model covers.
struct NotModeled {};

/// Returns the cursor position change for a key.
///
/// Fails for a key that isn't modeled.
/// For testing code, to verify a pattern is internally consistent.
[[nodiscard]] std::expected<int, NotModeled> GetDelta(Key key);

/// Returns the cursor position change for a sequence of keys.
///
/// Fails if any key isn't modeled.
/// For testing code, to verify a pattern is internally consistent.
[[nodiscard]] std::expected<int, NotModeled> GetDelta(const KeySeq& keys);

/// True if key is one the tester must never send.
///
/// Covers the three enter usage IDs and tab,
/// as well as any modifier other than left shift.
/// Pressing enter could submit a form or run a typed command;
/// tab could move focus to another field.
/// Ctrl-M, Ctrl-J, and Ctrl-I are enter and tab equivalents.
/// Gui or Alt combinations often activate shortcuts and aren't needed.
/// Refusing them at the send site bounds what the emulated keyboard can do.
[[nodiscard]] bool IsBlocked(Key key);

}  // namespace key
}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_KEY_H_
