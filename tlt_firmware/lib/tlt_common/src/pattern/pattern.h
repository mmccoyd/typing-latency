// Key sequences to switch between Pattern's A and B sequences on screen.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_H_

#include <utility>

#include "pattern/key_seq.h"

namespace typing_latency_tester {

// Key sequences to switch between Pattern's A and B sequences on screen.
//
// Keys might be
//
// -    Printable characters: HID_KEY_A
// -    Movement or editing keys: HID_KEY_BACKSPACE, HID_KEY_ARROW_RIGHT
// -    Each with any active modifiers
struct Pattern {
 public:
  /// Constructs from sequences of Keys to type.
  Pattern(const char* name, const char* use, KeySeq clear_and_at_sensor,
          KeySeq a_from_sensor, KeySeq b_from_a, KeySeq a_from_b,
          KeySeq sensor_from_a)
      : name(name),
        use(use),
        clear_and_at_sensor(std::move(clear_and_at_sensor)),
        a_from_sensor(std::move(a_from_sensor)),
        b_from_a(std::move(b_from_a)),
        a_from_b(std::move(a_from_b)),
        sensor_from_a(std::move(sensor_from_a)) {}

  const char* name;
  const char* use;
  KeySeq clear_and_at_sensor;
  KeySeq a_from_sensor;
  KeySeq b_from_a;
  KeySeq a_from_b;
  KeySeq sensor_from_a;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_H_
