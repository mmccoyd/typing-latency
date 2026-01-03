// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "key.h"

#ifdef ARDUINO
#include <class/hid/hid.h>
#else
#include "extern/hid.h"
#endif

namespace typing_latency_tester {

Key Base(uint8_t keycode) { return {0, keycode}; }
Key Shift(uint8_t keycode) { return {KEYBOARD_MODIFIER_LEFTSHIFT, keycode}; }

namespace key {

our::expected<int, bool> GetDelta(Key key) {
  // Left shift is the only supported modifier
  if (key.modifier & ~KEYBOARD_MODIFIER_LEFTSHIFT) {
    return our::unexpected<bool>(false);
  }
  // Normal keys move +1
  auto keycode = key.keycode;
  if ((HID_KEY_A <= keycode && keycode <= HID_KEY_0) ||
      (HID_KEY_SPACE <= keycode && keycode <= HID_KEY_SLASH)) {
    return 1;
  }
  // The remaining keys must not be shifted
  if (key.modifier) {
    return our::unexpected<bool>(false);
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
  return our::unexpected<bool>(false);
}

our::expected<int, bool> GetDelta(const Keys& keys) {
  auto cursor_delta = 0;
  for (auto k : keys) {
    if (auto delta = GetDelta(k))
      cursor_delta += *delta;
    else
      return our::unexpected<bool>(false);
  }
  return cursor_delta;
}

}  // namespace key
}  // namespace typing_latency_tester
