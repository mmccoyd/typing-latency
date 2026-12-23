// Type, copy the sensor stream, get time, and delay on the native platform.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_NATIVE_SRC_BOARD_BOARD_H_
#define TLT_FIRMWARE_LIB_TLT_NATIVE_SRC_BOARD_BOARD_H_

#include <cstdint>
#include <functional>
#include <span>
#include <string_view>
#include <utility>

#include "data_types.h"
#include "pal/board.h"
#include "pattern/key.h"
#include "pattern/key_seq.h"
#include "util/hid_times.h"

namespace typing_latency_tester {

/// Board whose clock advances only from delay calls.
///
/// Its sensor stream is a function of time.
class BoardFake : public Board {
 public:
  /// What the fake stream reads at a time: 12 bits, bit 15 flagged.
  using ReadSource = std::function<uint16_t(impl::Microseconds)>;

  /// How far back the fake stream keeps reads, as the device's ring does.
  static constexpr impl::SpanUs kRingSpan{16'000};

  /// Ignores its pin argument, there to match other board implementations.
  explicit BoardFake(uint32_t /*sensor_pin*/) {}

  /// Replaces the stream's source; the default is flat at 40.
  void set_read_source(ReadSource source) { source_ = std::move(source); }

  /// Does nothing and returns true.
  bool Setup() { return true; }

  /// Returns "Native build", as the host build has no board.
  [[nodiscard]] std::string_view Name() const override {
    return "Native build";
  }

  /// Types nothing and returns 0.
  size_t Type(char /*character*/) override { return 0; }
  /// Types nothing and returns 0.
  size_t Type(std::string_view /*characters*/) override { return 0; }
  /// Types nothing and returns 0.
  size_t FormatAndType(int32_t /*val*/) override { return 0; }
  /// Types nothing and returns 0.
  size_t FormatFloatAndType(float /*val*/) override { return 0; }

  /// Types nothing and returns an empty `HidTimes`.
  [[nodiscard]] HidTimes Type(const Key& /*key*/) override {
    return HidTimes{};
  }
  /// Types nothing and returns the size of its input.
  size_t Type(const KeySeq& keys) override { return keys.size(); }

  /// Evaluates the source per read, advancing the clock to the span's end.
  ///
  /// The clock advances as `delay` would move it.
  /// Lapped if the span is older than `kRingSpan`.
  [[nodiscard]] std::expected<impl::Microseconds, ReadsError> CopyReads(
      impl::Microseconds at, std::span<uint16_t> out) override;

  /// Returns microseconds timestamp since board created.
  [[nodiscard]] impl::Microseconds micros() const override;
  /// Returns milliseconds timestamp since board created.
  [[nodiscard]] impl::Milliseconds millis() const override;

  /// Increments time by argument microseconds.
  void delayMicroseconds(impl::SpanUs us) override;
  /// Increments time by argument milliseconds.
  void delay(impl::SpanMs ms) override;

  /// Jumps the clock forward by a 64-bit span, which no `delay` can express.
  ///
  /// For tests that start above the 32-bit range.
  void AdvanceClock(impl::Microseconds by);

 private:
  impl::Microseconds micro_{0};
  impl::Milliseconds milli_{0};
  ReadSource source_{[](impl::Microseconds /*time*/) { return uint16_t{40}; }};
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_NATIVE_SRC_BOARD_BOARD_H_
