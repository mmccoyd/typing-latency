/// Text reports of latencies. One typed, one 'end' serial JSON doc.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_REPORT_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_REPORT_H_

#include <cstdint>

#include "pal/board.h"
#include "pal/print.h"
#include "sampler.h"


namespace typing_latency_tester::report {

/// Reset output strings for new latencies
void UpdateCommon(const Sampler& sampler);

/// Type report into user's window
void SendTypedReport(Board& board, const Sampler& sampler);

/// Send detailed report to serial port
void SendSerialReport(Board& board, TltPrint& serial_cdc,
                      const Sampler& sampler);

/// Number of characters in histogram (at 10ms each), not counting final zero
///
/// 15 is a compact display, but will saturate on the right for long latencies.
/// 40 shows bad latencies, but eats up comment space on right of the line.
///
/// uint64_t to bin against the 64-bit latency count without a width mismatch,
/// despite the 32-bit platform.
constexpr uint64_t kHistLen = 30;

} // namespace typing_latency_tester::report

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_REPORT_H_
