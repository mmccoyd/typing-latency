// Keys we type and how much they move the cursor
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_PATTERN_KEY_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_PATTERN_KEY_H_

#include <cstdint>
#include <vector>

#include "system/expected.h"

namespace typing_latency_tester {

/// Key we type with modifiers. Such a 'a', shifted 'a', or left arrow.
///
/// Uses uint8 for the active modifiers and for each keycode,
/// matching TinyUSB use in <class/hid/hid.h>, and USB use.
struct Key {
  Key(uint8_t modifier, uint8_t keycode)
      : modifier(modifier), keycode(keycode) {}
  uint8_t modifier = 0;  /// Bit mask of R/L GUI/Alt/Shift/Ctrl
  uint8_t keycode = 0;   /// HID_KEY_XXX code
};
/// Sequence of keys. (Vector for ease of creation. Likely const static anyway.)
using Keys = std::vector<Key>;

/// Return unmodified press of keycode
Key Base(uint8_t keycode);
/// Return left shifted press of keycode
Key Shift(uint8_t keycode);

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

/// Get one Key's cursor position delta.
our::expected<int, bool> GetDelta(Key key);

/// Get sequence of Keys' cursor position delta.
our::expected<int, bool> GetDelta(const Keys& keys);

}  // namespace key
}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_PATTERN_KEY_H_
