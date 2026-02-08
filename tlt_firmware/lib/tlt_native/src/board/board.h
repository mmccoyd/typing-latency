// Read light sensor, get time, and delay on native platform
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_HOST_SRC_BOARD_BOARD_H_
#define TLT_FIRMWARE_LIB_TLT_HOST_SRC_BOARD_BOARD_H_

#include <cstdint>

#include "pal/board.h"
#include "system/chrono.h"

namespace typing_latency_tester {

/// Read light sensor, get time, or delay on native platform
class BoardNative : public Board {
 public:
  explicit BoardNative(uint32_t pin) : pin_(pin) {}
  /// Return fake sensor value of 10.
  uint32_t Read() const override;

  /// Return microseconds timestamp since class loaded
  impl::Microseconds micros() const override;
  /// Return milliseconds timestamp since class loaded
  impl::Milliseconds millis() const override;

  /// Sleep for argument microseconds
  void delayMicroseconds(impl::Microseconds us) override;
  /// Sleep for argument milliseconds
  void delay(impl::Milliseconds ms) override;

 private:
  uint32_t pin_;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_HOST_SRC_BOARD_BOARD_H_
