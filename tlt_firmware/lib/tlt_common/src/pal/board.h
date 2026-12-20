// Interface to type, copy the sensor stream, get time, or delay.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_BOARD_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_BOARD_H_

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <expected>
#include <span>
#include <string_view>

#include "data_types.h"
#include "pattern/key.h"
#include "pattern/key_seq.h"
#include "util/hid_times.h"

namespace typing_latency_tester {

/// Time between the sensor stream's reads: one ADC conversion at the full rate.
///
/// The stream runs from boot, so any time since names a read.
constexpr impl::SpanUs kReadPeriod{2};

/// Why `Board::CopyReads` couldn't deliver the sensor reads.
enum class ReadsError : uint8_t {
  /// By the copy, the span's first read was older than the stream keeps.
  kLapped,
  /// The stream lost reads, so nothing before now can be timed.
  ///
  /// The board has re-based, and spans from now on can.
  kOverflowed,
  /// The stream isn't delivering: not started, or stalled.
  kStalled,
};

/// The wire's `bright_fail_reason` value for a stream error.
///
/// Shared by `start` and `ab`.
[[nodiscard]] constexpr std::string_view WireName(ReadsError error) {
  switch (error) {
    using enum ReadsError;
    case kLapped:
      return "lapped";
    case kOverflowed:
      return "overflowed";
    case kStalled:
      return "stalled";
  }
  return "stalled";  // unreachable with a valid enum; keeps the JSON valid
}

/// Interface to type, copy the sensor stream, get time, or delay.
class Board {
 public:
  virtual ~Board() = default;

  /// Returns the board's name for the reports, such as "Pimoroni Tiny 2350".
  [[nodiscard]] virtual std::string_view Name() const = 0;

  /// Types character's key, waiting for release ack.
  virtual size_t Type(char character) = 0;
  /// Types the text's keys, all of the view, waiting for final release ack.
  virtual size_t Type(std::string_view characters) = 0;
  /// Types integer formatting's keys, waiting for final release ack.
  virtual size_t FormatAndType(int32_t val) = 0;
  /// Types float formatting's keys, waiting for final release ack.
  virtual size_t FormatFloatAndType(float val) = 0;

  /// Types Key, waiting for release ack.
  [[nodiscard]] virtual HidTimes Type(const Key& key) = 0;
  /// Types Keys, waiting for final release ack.
  virtual size_t Type(const KeySeq& keys) = 0;

  /// Fills all of `out` with reads of the sensor stream.
  ///
  /// Starts from the read nearest `at`, and blocks until the last has landed.
  ///
  /// Each read is 12 bits, bit 15 set where the ADC flagged it.
  /// The first is at the time returned, within a μs of `at`, and the rest
  /// follow at `kReadPeriod`; so spans asked for 1,000 μs apart tile.
  /// On an error the reads aren't to be trusted, and `out` may be partial.
  [[nodiscard]] virtual std::expected<impl::Microseconds, ReadsError> CopyReads(
      impl::Microseconds at, std::span<uint16_t> out) = 0;

  /// Returns microseconds timestamp.
  [[nodiscard]] virtual impl::Microseconds micros() const = 0;
  /// Returns milliseconds timestamp.
  [[nodiscard]] virtual impl::Milliseconds millis() const = 0;

  /// Pauses for argument microseconds.
  virtual void delayMicroseconds(impl::SpanUs us) = 0;
  /// Pauses for argument milliseconds.
  virtual void delay(impl::SpanMs ms) = 0;
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_BOARD_H_
