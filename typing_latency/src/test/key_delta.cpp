// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "test.h"

#ifdef AUNIT_CAN_USE
#include <AUnit.h>
#include <Keyboard.h>  // for KEY_BACKSPACE, etc

#include "../util/key_delta.h"

namespace typing_latency_tester {

// === Test single keys

test(keydelta_not_modeled) {
  const auto keys = {KEY_ESC, KEY_UP_ARROW};
  for (auto c : keys) {
    auto delta = key_delta::GetDelta(c);
    assertFalse(delta.has_value());
  }
}

test(keydelta_printable) {
  const auto keys = {'0', 'a', 'A', '%'};
  for (auto c : keys) {
    auto delta = key_delta::GetDelta(c);
    assertTrue(delta.has_value());
    assertEqual(*delta, 1);
  }
}

test(keydelta_left_moving) {
  const auto keys = {KEY_BACKSPACE, KEY_LEFT_ARROW};
  for (auto c : keys) {
    auto delta = key_delta::GetDelta(c);
    assertTrue(delta.has_value());
    assertEqual(*delta, -1);
  }
}

test(keydelta_not_moving) {
  const auto keys = {KEY_DELETE};
  for (auto c : keys) {
    auto delta = key_delta::GetDelta(c);
    assertTrue(delta.has_value());
    assertEqual(*delta, 0);
  }
}

test(keydelta_right_moving) {
  const auto keys = {KEY_RIGHT_ARROW};
  for (auto c : keys) {
    auto delta = key_delta::GetDelta(c);
    assertTrue(delta.has_value());
    assertEqual(*delta, 1);
  }
}

// === Test key sequences

test(keydelta_sequence_good) {
  const Keys keys = {'a', 'b', 'c', KEY_LEFT_ARROW};
  auto delta = key_delta::GetDelta(keys);
  assertTrue(delta.has_value());
  assertEqual(*delta, 2);
}

test(keydelta_sequence_bad) {
  const Keys keys = {'a', 'b', KEY_UP_ARROW, 'c'};
  auto delta = key_delta::GetDelta(keys);
  assertFalse(delta.has_value());
}
}  // namespace typing_latency_tester
#endif  // AUNIT_CAN_USE
