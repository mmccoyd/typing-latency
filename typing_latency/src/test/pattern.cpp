// Test pattern checking code
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "../pattern.h"

#include <AUnit.h>
#include <Arduino.h>   // String
#include <Keyboard.h>  // KEY_XX

#include "../tl/expected.hpp"

namespace typing_latency_tester {

test(pattern_bad_key) {
  Pattern bad_key{"bad", "tests", {KEY_UP_ARROW}, {}, {}, {}, {}};
  auto res = bad_key.Validate();
  assertFalse(res.has_value());
}

test(pattern_bad_clear) {
  Pattern bad_key{"bad", "tests", {KEY_LEFT_ARROW}, {}, {}, {}, {}};
  auto res = bad_key.Validate();
  assertFalse(res.has_value());
}

test(pattern_good_clear) {
  Pattern bad_key{"bad", "tests", {' ', KEY_LEFT_ARROW}, {}, {}, {}, {}};
  auto res = bad_key.Validate();
  assertTrue(res.has_value());
}

test(pattern_bad_centercenter) {
  Pattern bad_key{"bad", "tests", {}, {'a'}, {}, {}, {'b'}};
  auto res = bad_key.Validate();
  assertFalse(res.has_value());
}

test(pattern_bad_ab) {
  Pattern bad_key{"bad",           "tests",         {},   {},
                  {'f', 'o', 'o'}, {KEY_BACKSPACE}, {'b'}};
  auto res = bad_key.Validate();
  assertFalse(res.has_value());
}

}  // namespace typing_latency_tester
