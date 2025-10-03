//
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_UTIL_LOGGER_H_
#define TYPING_LATENCY_SRC_UTIL_LOGGER_H_

#include <Arduino.h>

// Logs to any Arduino Print object, accepts argument list of mixed types
class Logger {
 public:
  // Save the output and begin Serial
  void begin(Print& output, uint32_t baud_rate = 9600) {
    output_ = &output;
    Serial.begin(baud_rate);
    // Wait if native USB
    while (!Serial) {
    }
  }

  // Log with just one argument
  template <typename T>
  void Log(T message) {
    output_->print(millis());
    output_->print(" ");
    output_->println(message);
  }

  // Log with one const char* string argument  (overload)
  void Log(const char* message) {
    output_->print(millis());
    output_->print(" ");
    output_->println(message);
  }
  // Log with one String argument  (overload)
  void Log(const String& message) {
    output_->print(millis());
    output_->print(" ");
    output_->println(message);
  }

  // Log with multiple arguments  (recurse internally)
  template <typename T, typename... Args>
  void Log(T firstArg, Args... args) {
    output_->print(millis());
    output_->print(" ");
    output_->print(firstArg);
    LogRemaining(args...);
    output_->println();
  }

 private:
  // Log first of and recurse on rest of remaining
  template <typename T, typename... Args>
  void LogRemaining(T first_arg, Args... args) {
    output_->print(first_arg);
    LogRemaining(args...);
  }

  // Log final remaining
  template <typename T>
  void LogRemaining(T arg) {
    output_->print(arg);
  }

  Print* output_;
};

extern Logger Log;
#endif  // TYPING_LATENCY_SRC_UTIL_LOGGER_H_
