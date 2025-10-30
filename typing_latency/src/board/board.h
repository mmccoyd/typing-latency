// Wrap Arduino board functions
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_BOARD_BOARD_H_
#define TYPING_LATENCY_SRC_BOARD_BOARD_H_

#include <cstddef>
#include <cstdint>

#include "../../config.h"
#include "../system/chrono.h"

namespace typing_latency_tester {
namespace impl {

/// Wrapper around Arduino core board methods
//
// There is a modest performance cost.
// Board::micros() is 10% slower than calling ::micros(),
// on a 48 MHz SAMD21.
// As we ultimately care about milliseconds, that seems fine.
class Board {
 public:
  /// Pins: Read the pin with the analog light sensor
  int analogRead();

  // Timing

  Microseconds micros();
  Milliseconds millis();
  void delayMicroseconds(Microseconds us);
  void delay(Milliseconds ms);

  // Serial

  // Serial print
  static size_t print(int32_t val);
  static size_t print(const char* characters);

  // Serial print with line ending
  static size_t println();
  static size_t println(int32_t val);
  static size_t println(const char* characters);

  static size_t write(char character);

  // Keyboard

  // Keyboard
  static size_t type(int32_t val);
  static size_t type(const char* characters);

  // Keyboard with line ending
  static size_t typeln();
  static size_t typeln(int32_t val);
  static size_t typeln(const char* characters);

  static size_t typechar(char character);

 private:
  uint8_t sensor_pin_ = kSensorPin;
};
}  // namespace impl

// Instance

extern impl::Board board;

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_BOARD_BOARD_H_
