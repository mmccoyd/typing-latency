/// Text reports of latencies. One typed, one 'end' serial JSON doc.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_REPORT_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_REPORT_H_

#include "pal/board.h"
#include "pal/print.h"
#include "sampler.h"

namespace typing_latency_tester {
namespace report {

/// Reset output strings for new latencies
void UpdateCommon(const Sampler& sampler);

/// Type report into user's window
void SendTypedReport(Board& board, const Sampler& sampler);

/// Send detailed report to serial port
void SendSerialReport(const Board& board, TltPrint& serial_cdc,
                      const Sampler& sampler);

/// Number of characters in histogram (at 10ms each), not counting final zero
///
/// Around 15 is a compact display, but it will saturate on the right for long
/// latencies. Using 40 or 50 may give more insight into really bad
/// latencies, but eats up the handy unwrapped comment space at the end
/// of the line.
constexpr auto kHistLen = 30lu;

}  // namespace report
}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_REPORT_H_
