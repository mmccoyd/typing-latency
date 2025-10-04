// Top level class that sketch setup() and loop() interacts with
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_TYPING_LATENCY_TESTER_H_
#define TYPING_LATENCY_SRC_TYPING_LATENCY_TESTER_H_

// Interface that .ino uses
//
// Initializes a static Log instance connected to Serial
class TypingLatencyTester {
 public:
  // Create our tester
  // Use: usually to create in global scope in .ino
  explicit TypingLatencyTester(int sensor_pin) : sensor_pin_(sensor_pin) {}

  // Set our static access to the serial device
  // void init();//Print& output);

  // Respond to button a
  void button_a_pressed();

  // Respond to button b
  void button_b_pressed();

 private:
  const int sensor_pin_;
};
#endif  // TYPING_LATENCY_SRC_TYPING_LATENCY_TESTER_H_
