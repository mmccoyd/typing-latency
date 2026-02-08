/// Read light sensor, get time, or delay on Arduino
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_MICRO_SRC_BOARD_BOARD_H_
#define TLT_FIRMWARE_LIB_TLT_MICRO_SRC_BOARD_BOARD_H_

#include <cstdint>

#include "pal/board.h"
#include "system/chrono.h"

namespace typing_latency_tester {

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

#endif  // TLT_FIRMWARE_LIB_TLT_MICRO_SRC_BOARD_BOARD_H_
