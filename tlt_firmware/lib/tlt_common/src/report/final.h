// Text reports of latencies. One typed, one 'end' serial JSON doc.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_FINAL_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_FINAL_H_

#include <array>
#include <cstddef>

#include "pal/board.h"
#include "pal/print.h"
#include "sampler.h"

namespace typing_latency_tester::report {

/// Number of characters in histogram (at 10 ms each).
///
/// 15 is a compact display, but will saturate on the right for long latencies.
/// 40 shows bad latencies, but eats up comment space on right of the line.
constexpr size_t kHistLen = 30;

/// Number of characters in the range text, `min med max` at three each.
constexpr size_t kRangeLen = 11;

/// What both reports say about a run's latencies.
///
/// The range text, the histogram's bin counts, and the histogram's characters.
///
/// Covers only the transitions that placed a latency.
/// With none, the range reads `--- --- ---`, every bin is zero,
/// and the histogram is blank;
/// the end message sends the two strings as null.
struct LatencySummary {
  /// Transitions with a latency, the count the rest summarizes.
  size_t latency_count;
  /// "min med max" in ms, each clamped to three digits, with no terminator.
  std::array<char, kRangeLen> range;
  /// Latencies per 10 ms bin, the last bin taking everything past it.
  std::array<unsigned, kHistLen> hist_counts;
  /// One level character per bin, with no terminator.
  std::array<char, kHistLen> hist;
};

/// Sorts and bins the run's latencies into the summary both reports print.
[[nodiscard]] LatencySummary Summarize(const Sampler::Latencies& latencies);

/// Types report into user's window.
void SendTypedReport(Board& board, const LatencySummary& summary);

/// Sends detailed report to serial port.
void SendSerialReport(Board& board, TltPrint& serial_cdc,
                      const Sampler& sampler, const LatencySummary& summary);

}  // namespace typing_latency_tester::report

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_FINAL_H_
