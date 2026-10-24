// Min, mean, and max of timed figures, for the benchmarks' lines
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_STATS_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_STATS_H_

#include <cstdint>

#include "data_types.h"
#include "pal/print.h"

namespace typing_latency_tester::impl {

/// Min, mean, and max of µs figures
struct Stats {
  uint32_t min{UINT32_MAX};
  uint32_t max{0};
  uint64_t sum{0};
  uint32_t count{0};

  /// Add us to stats
  void Add(Microseconds us);
  /// Mean of collected, or 0 if none
  [[nodiscard]] uint32_t Mean() const {
    return count > 0 ? static_cast<uint32_t>(sum / count) : 0;
  }
  /// Print as "min mean max", 0 for each when empty
  void Print(TltPrint& out) const;
};

}  // namespace typing_latency_tester::impl

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_STATS_H_
