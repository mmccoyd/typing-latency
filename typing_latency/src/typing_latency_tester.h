// Top level latency tester class. Accessed by the Arduino .ino file.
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

  // Setup, hardware report, logging errors
  void Setup();

  // Respond to main button by running test
  void ButtonMainPressed();

  // Respond to secondary button by selecting next pattern
  void ButtonSecondPressed() { pattern_list_.Next(); }

 private:
  const int sensor_pin_;
  PatternList pattern_list_ = PatternList();
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_TYPING_LATENCY_TESTER_H_
