// Top level latency tester class
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_TYPING_LATENCY_TESTER_H_
#define TYPING_LATENCY_SRC_TYPING_LATENCY_TESTER_H_

#include "pattern_list.h"

namespace typing_latency_tester {

// Top level latency tester class
//
// Orchestrates the whole process when requested by the .ino file.
class TypingLatencyTester {
 public:
  // Create tester
  // Use: usually as global scope in .ino
  explicit TypingLatencyTester(int sensor_pin) : sensor_pin_(sensor_pin) {}

  void setup() { pattern_list_.setup(); }

  // Respond to button a
  void button_a_pressed();

  // Respond to button b
  void button_b_pressed();

 private:
  const int sensor_pin_;
  PatternList pattern_list_ = PatternList();
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_TYPING_LATENCY_TESTER_H_
