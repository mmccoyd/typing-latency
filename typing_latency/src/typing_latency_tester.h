// Top level latency tester class
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_TYPING_LATENCY_TESTER_H_
#define TYPING_LATENCY_SRC_TYPING_LATENCY_TESTER_H_

#include "pattern/pattern_list.h"

namespace typing_latency_tester {

// Top level latency tester class
//
// Orchestrates the whole process when requested by the .ino file.
class TypingLatencyTester {
 public:
  // Construct bare class
  // Use: usually at global scope in .ino
  explicit TypingLatencyTester(int sensor_pin) : sensor_pin_(sensor_pin) {}

  // Setup, logging errors
  void setup() { pattern_list_.setup(); }

  // Respond to main button by running test
  void button_main_pressed();

  // Respond to secondary button by selecting next pattern
  void button_second_pressed() { pattern_list_.Next(); }

 private:
  const int sensor_pin_;
  PatternList pattern_list_ = PatternList();
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_TYPING_LATENCY_TESTER_H_
