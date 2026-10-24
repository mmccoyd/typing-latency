/// Type, read light sensor, get time, and delay on native platform

// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_NATIVE_SRC_BOARD_BOARD_H_
#define TLT_FIRMWARE_LIB_TLT_NATIVE_SRC_BOARD_BOARD_H_

#include <cstdint>
#include <functional>
#include <utility>

#include "data_types.h"
#include "pal/board.h"
#include "pattern/key.h"
#include "util/hid_times.h"

namespace typing_latency_tester {

/// Board whose clock advances only from delay calls, and whose sensor
/// stream is a function of time.
class BoardFake : public Board {
 public:
  /// What the fake stream reads at a time: 12 bits, bit 15 flagged.
  using ReadSource = std::function<uint16_t(impl::Microseconds)>;

  /// How far back the fake stream keeps reads, as the device's ring does.
  static constexpr impl::Microseconds kRingSpan{16'000};

  /// Ignores its pin argument, there to match other board implementations.
  explicit BoardFake(uint32_t) {}

  /// Replace the stream's source; the default is flat at 40, `Read()`'s 10
  /// at the stream's 12-bit scale.
  void SetReadSource(ReadSource source) { source_ = std::move(source); }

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

  /// Evaluate the source per read, advancing the clock to the span's end
  /// as `delay` would; lapped if the span is older than `kRingSpan`.
  [[nodiscard]] tl::expected<impl::Microseconds, ReadsError> CopyReads(
      impl::Microseconds at, size_t count, uint16_t* out) override;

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
  ReadSource source_{[](impl::Microseconds) { return uint16_t{10 << 2}; }};
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_NATIVE_SRC_BOARD_BOARD_H_
