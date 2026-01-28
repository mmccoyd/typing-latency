/// Interface and class to read light sensor.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_BOARD_SENSOR_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_BOARD_SENSOR_H_

#include <cstdint>

/// Interface to read light sensor
class Sensor {
 public:
  virtual ~Sensor() = default;
  /// Read sensor
  ///
  /// Logically, reading doesn't change the sensor.
  /// But a mock might use reads as a proxy for a mutable clock changing, and
  /// the sensor can change with time.
  virtual uint32_t Read() const = 0;
};

/// Read light sensor on a pin
class SensorArduino : public Sensor {
 public:
  explicit SensorArduino(uint32_t pin) : pin_(pin) {}
  uint32_t Read() const override;

 private:
  uint32_t pin_;
};

#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_BOARD_SENSOR_H_
