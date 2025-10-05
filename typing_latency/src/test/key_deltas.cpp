// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include <AUnit.h>
#include <Keyboard.h>  // for KEY_BACKSPACE, etc

#include <vector>

#include "../tl/expected.hpp"
#include "../util/key_deltas.h"

// === KeyDeltas: one key

test(keydeltas_not_modeled) {
  const auto keys = {KEY_ESC, KEY_UP_ARROW};
  for (auto c : keys) {
    auto delta = KeyDeltas::GetDelta(c);
    assertFalse(delta.has_value());
  }
}

test(keydeltas_printable) {
  const auto keys = {'0', 'a', 'A', '%'};
  for (auto c : keys) {
    auto delta = KeyDeltas::GetDelta(c);
    assertTrue(delta.has_value());
    assertEqual(*delta, 1);
  }
}

test(keydeltas_left_moving) {
  const auto keys = {KEY_BACKSPACE, KEY_LEFT_ARROW};
  for (auto c : keys) {
    auto delta = KeyDeltas::GetDelta(c);
    assertTrue(delta.has_value());
    assertEqual(*delta, -1);
  }
}

test(keydeltas_not_moving) {
  const auto keys = {KEY_DELETE};
  for (auto c : keys) {
    auto delta = KeyDeltas::GetDelta(c);
    assertTrue(delta.has_value());
    assertEqual(*delta, 0);
  }
}

test(keydeltas_right_moving) {
  const auto keys = {KEY_RIGHT_ARROW};
  for (auto c : keys) {
    auto delta = KeyDeltas::GetDelta(c);
    assertTrue(delta.has_value());
    assertEqual(*delta, 1);
  }
}

// === KeyDeltas: key sequence

test(keydeltas_sequence_good) {
  const Keys keys = {'a', 'b', 'c', KEY_LEFT_ARROW};
  auto delta = KeyDeltas::GetDelta(keys);
  assertTrue(delta.has_value());
  assertEqual(*delta, 2);
}

test(keydeltas_sequence_bad) {
  const Keys keys = {'a', 'b', KEY_UP_ARROW, 'c'};
  auto delta = KeyDeltas::GetDelta(keys);
  assertFalse(delta.has_value());
}
