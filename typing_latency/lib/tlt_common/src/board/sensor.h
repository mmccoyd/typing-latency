/// Interface and class to read light sensor.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_BOARD_SENSOR_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_BOARD_SENSOR_H_

#include <cstdint>

/// Read light sensor interface
class Sensor {
 public:
  virtual ~Sensor() = default;
  /// Read sensor
  ///
  /// Non-const as reading could affect future behavior or test class state.
  virtual uint32_t Read() = 0;
};

/// Read light sensor on a pin
class SensorArduino : public Sensor {
 public:
  explicit SensorArduino(uint32_t pin) : pin_(pin) {}
  uint32_t Read() override;

 private:
  uint32_t pin_;
};

#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_BOARD_SENSOR_H_
