// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pattern/key.h"

#ifdef ARDUINO
#include <class/hid/hid.h>
#else
#include "extern/hid.h"
#endif

namespace typing_latency_tester {

Key Base(uint8_t keycode) { return {0, keycode}; }

Key Shift(uint8_t keycode) { return {KEYBOARD_MODIFIER_LEFTSHIFT, keycode}; }

namespace key {

std::expected<int, NotModeled> GetDelta(Key key) {
  // Left shift is the only supported modifier
  if (key.modifier & ~KEYBOARD_MODIFIER_LEFTSHIFT) {
    return std::unexpected(NotModeled{});
  }
  // Normal keys move +1
  auto keycode = key.keycode;
  if ((HID_KEY_A <= keycode && keycode <= HID_KEY_0) ||
      (HID_KEY_SPACE <= keycode && keycode <= HID_KEY_SLASH)) {
    return 1;
  }
  // The remaining keys must not be shifted
  if (key.modifier) {
    return std::unexpected(NotModeled{});
  }
  // Editing and movement keys
  if (keycode == HID_KEY_ARROW_LEFT) {
    return -1;
  }
  if (keycode == HID_KEY_BACKSPACE) {
    return -1;
  }
  if (keycode == HID_KEY_DELETE) {
    return 0;
  }
  if (keycode == HID_KEY_ARROW_RIGHT) {
    return 1;
  }
  return std::unexpected(NotModeled{});
}

std::expected<int, NotModeled> GetDelta(const KeySeq& keys) {
  auto cursor_delta = 0;
  for (auto k : keys) {
    // If modeled, add to tally
    if (auto delta = GetDelta(k))
      cursor_delta += *delta;
    else
      return std::unexpected(NotModeled{});
  }
  return cursor_delta;
}

bool IsBlocked(Key key) {
  // Left shift is the only modifier the tester sends.
  // Any other bit blocks the key, whatever its keycode.
  if (key.modifier & ~KEYBOARD_MODIFIER_LEFTSHIFT) {
    return true;
  }
  // Enter in its three HID forms (0x28 main, 0x58 keypad, 0x9E legacy),
  // plus tab (0x2B).
  const auto keycode = key.keycode;
  return keycode == HID_KEY_ENTER || keycode == HID_KEY_KEYPAD_ENTER ||
         keycode == HID_KEY_RETURN || keycode == HID_KEY_TAB;
}

}  // namespace key
}  // namespace typing_latency_tester
