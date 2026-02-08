/// Interface and class to read light sensor and clock
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_BOARD_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_BOARD_H_

#include <cstdint>

#include "system/chrono.h"

namespace typing_latency_tester {

/// Interface to read light sensor, get time, or delay
class Board {
 public:
  virtual ~Board() = default;
  /// Read light sensor
  ///
  /// Logically, reading doesn't change the sensor, by itself.
  virtual uint32_t Read() const = 0;

  /// Return microseconds timestamp
  virtual impl::Microseconds micros() const = 0;
  /// Return milliseconds timestamp
  virtual impl::Milliseconds millis() const = 0;

  /// Pause for argument microseconds
  virtual void delayMicroseconds(impl::Microseconds us) = 0;
  /// Pause for argument milliseconds
  virtual void delay(impl::Milliseconds ms) = 0;
};

/// Read light sensor, get time, or delay on Arduino
class BoardArduino : public Board {
 public:
  explicit BoardArduino(uint32_t pin) : pin_(pin) {}
  uint32_t Read() const override;

  impl::Microseconds micros() const override;
  impl::Milliseconds millis() const override;

  void delayMicroseconds(impl::Microseconds us) override;
  void delay(impl::Milliseconds ms) override;

 private:
  uint32_t pin_;
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_BOARD_H_
