// Min, mean, and max of timed figures, for the benchmarks' lines.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_STATS_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_STATS_H_

#include <cstdint>

#include "data_types.h"
#include "pal/print.h"

namespace typing_latency_tester::impl {

/// Min, mean, and max of µs spans, such as a function's time per call.
struct Stats {
  SpanUs min{SpanUs::max()};
  SpanUs max{SpanUs::zero()};
  /// Running total in µs, 64-bit so it can't wrap over many adds.
  uint64_t sum_us{0};
  uint32_t count{0};

  /// Adds a span to the stats.
  void Add(SpanUs us);
  /// Mean of collected, or 0 if none.
  [[nodiscard]] constexpr SpanUs Mean() const {
    return SpanUs{count > 0 ? static_cast<uint32_t>(sum_us / count) : 0};
  }
  /// Prints as "min mean max", 0 for each when empty.
  void Print(TltPrint& out) const;
};

}  // namespace typing_latency_tester::impl

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_STATS_H_
