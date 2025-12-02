/// Reports of latencies, capable of being typed over USB
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_REPORT_REPORT_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_REPORT_REPORT_H_

#include <array>

#include "sampler.h"
#include "system/chrono.h"

namespace typing_latency_tester {
namespace report {

/// Reset output strings for new latencies
void UpdateCommon(const Sampler& sampler);

/// Keyboard report
void SendTypedReport(const Sampler& sampler);

/// Serial report
void SendSerialReport(const Sampler& sampler);

/// Number of characters in histogram (at 10ms each), not counting final zero
///
/// Around 15 is a compact display, but it will saturate on the right for long
/// latencies. Using 40 or 50 may give more insight into really bad
/// latencies, but eats up the handy unwrapped comment space at the end
/// of the line.
constexpr auto kHistLen = 30lu;

}  // namespace report
}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_REPORT_REPORT_H_
