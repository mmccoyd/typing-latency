// A board whose sensor stream is served at once from a RAM fake ring.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_FAKE_RING_BOARD_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_FAKE_RING_BOARD_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string_view>

#include "benchmark/stats.h"
#include "data_types.h"
#include "pal/board.h"
#include "pattern/key.h"
#include "pattern/key_seq.h"

namespace typing_latency_tester::impl {

/// Reads the fake ring holds, the real ring's 8,192, 16.384 ms.
constexpr size_t kFakeRingReads = 8'192;
using RingReads = std::array<uint16_t, kFakeRingReads>;

/// The real board's time, with the sensor stream served from `ring`.
///
/// Times each `CopyReads` and the span from one call to the next.
///
/// The typing methods do nothing,
/// as the tester promises to only type when the user presses a button.
/// Nothing timed in the benchmark calls them.
class FakeRingBoard final : public Board {
 public:
  constexpr FakeRingBoard(Board& real, const RingReads& ring)
      : real_(real), ring_(ring) {}

  /// Returns the real board's name.
  [[nodiscard]] std::string_view Name() const override { return real_.Name(); }

  // Typing does nothing
  size_t Type(char /*character*/) override { return 0; }
  size_t Type(std::string_view /*characters*/) override { return 0; }
  size_t FormatAndType(int32_t /*val*/) override { return 0; }
  size_t FormatFloatAndType(float /*val*/) override { return 0; }
  [[nodiscard]] HidTimes Type(const Key& /*key*/) override { return {}; }
  size_t Type(const KeySeq& /*keys*/) override { return 0; }

  // Time is the real board's
  [[nodiscard]] Microseconds micros() const override { return real_.micros(); }
  [[nodiscard]] Milliseconds millis() const override { return real_.millis(); }
  void delayMicroseconds(SpanUs us) override { real_.delayMicroseconds(us); }
  void delay(SpanMs ms) override { real_.delay(ms); }

  /// Copies the reads at `at` from the fake ring, without waiting.
  ///
  /// The ring's time 0 is at slot 0.
  /// Copies as the real stream copies, in two runs where the span wraps.
  [[nodiscard]] std::expected<Microseconds, ReadsError> CopyReads(
      Microseconds at, std::span<uint16_t> out) override;

  /// Forgets what's timed so far, as after a warm-up.
  void Reset();
  /// Closes the last ms, which no call follows.
  void Close();

  /// Retrieves the per-ms stats, one call's entry to the next.
  [[nodiscard]] constexpr const Stats& per_ms() const { return per_ms_; }
  /// Retrieves the copy stats, the copy alone within each call.
  [[nodiscard]] constexpr const Stats& copy() const { return copy_; }

 private:
  Board& real_;
  const RingReads& ring_;
  Stats per_ms_;
  Stats copy_;
  bool opened_{false};
  Microseconds last_entry_{0};
};

}  // namespace typing_latency_tester::impl

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_FAKE_RING_BOARD_H_
