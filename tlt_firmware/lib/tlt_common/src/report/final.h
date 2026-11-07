/// Text reports of latencies. One typed, one 'end' serial JSON doc.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_REPORT_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_REPORT_H_

#include <array>
#include <cstdint>

#include "pal/board.h"
#include "pal/print.h"
#include "sampler.h"


namespace typing_latency_tester::report {

/// Number of characters in histogram (at 10ms each), not counting final zero
///
/// 15 is a compact display, but will saturate on the right for long latencies.
/// 40 shows bad latencies, but eats up comment space on right of the line.
///
/// uint64_t to bin against the 64-bit latency count without a width mismatch,
/// despite the 32-bit platform.
constexpr uint64_t kHistLen = 30;

/// What both reports say about a run's latencies: the range text, the
/// histogram's bin counts, and the histogram's characters.
struct LatencySummary {
  /// "min med max" in ms, each clamped to three digits, null terminated
  std::array<char, 12> range;
  /// Latencies per 10 ms bin, the last bin taking everything past it
  std::array<unsigned, kHistLen> hist_counts;
  /// One level character per bin, null terminated
  std::array<char, kHistLen + 1> hist;
};

/// Sort and bin the run's latencies into the summary both reports print.
[[nodiscard]] LatencySummary Summarize(const Sampler& sampler);

/// Type report into user's window
void SendTypedReport(Board& board, const LatencySummary& summary);

/// Send detailed report to serial port
void SendSerialReport(Board& board, TltPrint& serial_cdc,
                      const Sampler& sampler, const LatencySummary& summary);

} // namespace typing_latency_tester::report

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_REPORT_H_
