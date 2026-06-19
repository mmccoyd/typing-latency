/// Interface to type, read brightness, get time, or delay
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_BOARD_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_BOARD_H_

#include <cstdint>
#include <cstdlib>

#include "data_types.h"
#include "pattern/key.h"
#include "util/hid_times.h"

namespace typing_latency_tester {

/// Interface to type, read brightness, get time, or delay
class Board {
 public:
  virtual ~Board() = default;

  /// Type character's key, waiting for release ack
  virtual size_t Type(char character) = 0;
  /// Type string's keys, waiting for final release ack
  virtual size_t Type(const char* characters) = 0;
  /// Type integer formatting's keys, waiting for final release ack
  virtual size_t FormatAndType(int32_t val) = 0;
  /// Type float formatting's keys, waiting for final release ack
  virtual size_t FormatFloatAndType(float val) = 0;

  /// Type Key, waiting for release ack
  virtual HidTimes Type(const Key& key) = 0;
  /// Type Keys, waiting for final release ack
  virtual size_t Type(const KeySeq& keys) = 0;

  /// Read light sensor
  [[nodiscard]] virtual Brightness Read()
      const = 0;  // reading doesn't change real board

  /// Return microseconds timestamp
  [[nodiscard]] virtual impl::Microseconds micros() const = 0;
  /// Return milliseconds timestamp
  [[nodiscard]] virtual impl::Milliseconds millis() const = 0;

  /// Pause for argument microseconds
  virtual void delayMicroseconds(impl::Microseconds us) = 0;
  /// Pause for argument milliseconds
  virtual void delay(impl::Milliseconds ms) = 0;

  /// Pause a uniform-random time in [0, max).
  /// Used to decorrelate later timing from the host's USB poll phase.
  virtual void DelayRandomMicros(impl::Microseconds max) = 0;
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_BOARD_H_
