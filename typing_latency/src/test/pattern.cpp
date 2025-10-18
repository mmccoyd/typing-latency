// Test pattern checking code
//
// These test for the our::expected return.
// They don't enable the normal accompanying Serial message to the
// user, to reduce confusing clutter to the user in the normal
// startup messages.
// The Serial messages can be enabled for manually checking by
// setting `use_serial` to true in the test code.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "test.h"

#ifdef AUNIT_CAN_USE
#include <AUnit.h>
#include <Arduino.h>   // String
#include <Keyboard.h>  // KEY_XX

#include "../pattern/pattern.h"
#include "../system/expected.h"

namespace typing_latency_tester {

namespace {
// whether Validate should send error messages to serial port
const bool use_serial = false;
}  // namespace

test(pattern_bad_key) {
  Pattern patt{"bad_key", "tests", {KEY_UP_ARROW}, {}, {}, {}, {}};
  auto res = patt.Validate();
  assertFalse(res.has_value());
}

test(pattern_bad_clear) {
  Pattern patt{"bad_clear", "tests", {KEY_LEFT_ARROW}, {}, {}, {}, {}};
  auto res = patt.Validate(use_serial);
  assertFalse(res.has_value());
}

test(pattern_good_clear) {
  Pattern patt{"good_clear", "tests", {' ', KEY_LEFT_ARROW}, {}, {}, {}, {}};
  auto res = patt.Validate(use_serial);
  assertTrue(res.has_value());
}

test(pattern_bad_centercenter) {
  Pattern patt{"bad_center", "tests", {}, {'a'}, {}, {}, {'b'}};
  auto res = patt.Validate(use_serial);
  assertFalse(res.has_value());
}

test(pattern_bad_ab) {
  Pattern patt{"bad_ab",        "tests",         {},   {},
               {'f', 'o', 'o'}, {KEY_BACKSPACE}, {'b'}};
  auto res = patt.Validate(use_serial);
  assertFalse(res.has_value());
}

}  // namespace typing_latency_tester
#endif  // AUNIT_CAN_USE
