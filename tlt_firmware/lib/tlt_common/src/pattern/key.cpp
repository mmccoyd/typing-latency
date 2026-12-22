// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pattern/key.h"

#ifdef ARDUINO
#include <class/hid/hid.h>
#else
#include "extern/hid.h"
#endif

namespace typing_latency_tester::key {

// The header's own left shift bit must be the one TinyUSB sends.
static_assert(kLeftShift == KEYBOARD_MODIFIER_LEFTSHIFT);

std::expected<int, NotModeled> GetDelta(Key key) {
  // Left shift is the only supported modifier
  if (key.modifier & ~kLeftShift) {
    return std::unexpected(NotModeled{});
  }
  // Normal keys move +1
  auto keycode = key.keycode;
  if ((HID_KEY_A <= keycode && keycode <= HID_KEY_0) ||
      (HID_KEY_MINUS <= keycode && keycode <= HID_KEY_SLASH)) {
    return 1;
  }
  // The remaining keys must not be shifted
  if (key.modifier) {
    return std::unexpected(NotModeled{});
  }
  // Backspace
  if (keycode == HID_KEY_BACKSPACE) {
    return -1;
  }
  // Space
  if (keycode == HID_KEY_SPACE) {
    return 1;
  }
  // Others aren't modeled
  return std::unexpected(NotModeled{});
}

bool IsAllowed(Key key) {
  const auto [modifier, keycode] = key;

  // Letters, numbers, and symbols: bare or with left Shift.
  // Raw keycode hex to match the user doc definition of the allowed ranges.
  if (modifier == 0 || modifier == kLeftShift) {
    if (0x04 <= keycode && keycode <= 0x1D) return true;
    if (0x1E <= keycode && keycode <= 0x27) return true;
    if (0x2D <= keycode && keycode <= 0x38) return true;
  }

  // Backspace and Space: bare only
  if (modifier == 0 &&
      (keycode == HID_KEY_BACKSPACE || keycode == HID_KEY_SPACE)) {
    return true;
  }

  return false;
}

}  // namespace typing_latency_tester::key
