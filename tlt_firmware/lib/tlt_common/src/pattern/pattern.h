// Key sequences to switch between Pattern's A and B sequences on screen.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_H_

#include "pattern/key_seq.h"

namespace typing_latency_tester {

/// Key sequences that switch a line on screen between a Pattern's A and B.
///
/// Keys might be
///
/// -   Printable characters: HID_KEY_A
/// -   Movement or editing keys: HID_KEY_BACKSPACE, HID_KEY_ARROW_RIGHT
/// -   Each with any active modifiers
struct Pattern {
  /// Name the tester types when the pattern is selected.
  const char* name;
  /// Why to pick the pattern, as a short phrase.
  const char* use;
  /// Clears the area the pattern uses, leaving the cursor at the sensor.
  KeySeq clear_and_at_sensor;
  /// Goes to A from the sensor position.
  KeySeq a_from_sensor;
  /// Goes to B from A, the timed change.
  KeySeq b_from_a;
  /// Goes back to A from B.
  KeySeq a_from_b;
  /// Returns to the sensor position from A, when a test finishes.
  KeySeq sensor_from_a;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_H_
