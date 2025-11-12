// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "unit_test.h"

#ifdef AUNIT_CAN_USE
#include <AUnit.h>
#include <class/hid/hid.h>

#include "../pattern/key.h"

namespace typing_latency_tester {

// === Test single keys

test(keydelta_not_modeled) {
  const auto keys = {Base(HID_KEY_ESCAPE), Base(HID_KEY_ARROW_UP)};
  for (auto k : keys) {
    auto delta = key::GetDelta(k);
    assertFalse(delta.has_value());
  }
}

test(keydelta_printable) {  // cppcheck-suppress syntaxError
  const auto keys = {Base(HID_KEY_0), Base(HID_KEY_A), Shift(HID_KEY_A),
                     Shift(HID_KEY_5)};
  for (auto k : keys) {
    auto delta = key::GetDelta(k);
    assertTrue(delta.has_value());
    assertEqual(*delta, 1);
  }
}

test(keydelta_left_moving) {
  const auto keys = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_ARROW_LEFT)};
  for (auto k : keys) {
    auto delta = key::GetDelta(k);
    assertTrue(delta.has_value());
    assertEqual(*delta, -1);
  }
}

test(keydelta_not_moving) {
  const auto keys = {Base(HID_KEY_DELETE)};
  for (auto k : keys) {
    auto delta = key::GetDelta(k);
    assertTrue(delta.has_value());
    assertEqual(*delta, 0);
  }
}

test(keydelta_right_moving) {
  const auto keys = {Base(HID_KEY_ARROW_RIGHT)};
  for (auto k : keys) {
    auto delta = key::GetDelta(k);
    assertTrue(delta.has_value());
    assertEqual(*delta, 1);
  }
}

// === Test key sequences

test(keydelta_sequence_good) {
  const Keys keys = {Base(HID_KEY_A), Base(HID_KEY_B), Base(HID_KEY_C),
                     Base(HID_KEY_ARROW_LEFT)};
  auto delta = key::GetDelta(keys);
  assertTrue(delta.has_value());
  assertEqual(*delta, 2);
}

test(keydelta_sequence_bad) {
  const Keys keys = {Base(HID_KEY_A), Base(HID_KEY_B), Base(HID_KEY_ARROW_UP),
                     Base(HID_KEY_C)};
  auto delta = key::GetDelta(keys);
  assertFalse(delta.has_value());
}
}  // namespace typing_latency_tester
#endif  // AUNIT_CAN_USE
