/// Type, read light sensor, get time, and delay on native platform

// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_NATIVE_SRC_BOARD_BOARD_H_
#define TLT_FIRMWARE_LIB_TLT_NATIVE_SRC_BOARD_BOARD_H_

#include <cstdint>

#include "data_types.h"
#include "pal/board.h"
#include "pattern/key.h"
#include "util/hid_times.h"

namespace typing_latency_tester {

/// Board whose clock advances only from delay calls.
class BoardFake : public Board {
 public:
  /// Ignores its pin argument, there to to match other board implementations.
  explicit BoardFake(uint32_t) {}

  /// No nothing and return true.
  bool Setup() { return true; }

  /// Type nothing and return 0.
  size_t Type(char) override { return 0; }
  /// Type nothing and return 0.
  size_t Type(const char*) override { return 0; }
  /// Type nothing and return 0.
  size_t FormatAndType(int32_t) override { return 0; }
  /// Type nothing and return 0.
  size_t FormatFloatAndType(float) override { return 0; }

  /// Type nothing and return 0.
  HidTimes Type(const Key&) override { return HidTimes{}; }
  size_t Type(const KeySeq& keys) override { return keys.size(); }

  /// Read fake sensor value of 10.
  [[nodiscard]] Brightness Read() const override;

  /// Return microseconds timestamp since board created
  [[nodiscard]] impl::Microseconds micros() const override;
  /// Return milliseconds timestamp since board created
  [[nodiscard]] impl::Milliseconds millis() const override;

  /// Increment time by argument microseconds
  void delayMicroseconds(impl::Microseconds us) override;
  /// Increment time by argument milliseconds
  void delay(impl::Milliseconds ms) override;

  /// Increment time by a deterministic half of max, keeping tests reproducible.
  void DelayRandomMicros(impl::Microseconds max) override;

 private:
  impl::Microseconds micro_{0};
  impl::Milliseconds milli_{0};
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_NATIVE_SRC_BOARD_BOARD_H_
