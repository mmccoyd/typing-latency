// Send document messages to host over USB Serial in JSON
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "baseline.h"
#include "report/report.h"
#include "sample_array.h"

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_MESSAGE_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_MESSAGE_H_

namespace typing_latency_tester {

/// Send 'pre_start' to host, which is empty.
void SendPreStartMsg();

/// Send 'start' to host, with pattern, base A and B samples and separation.
void SendStartMsg(const Pattern& pattern, const SampleArraySmall& base_a,
                  const SampleArraySmall& base_b, const Baseline& baseline);

/// Send 'ab' to host, with bright, MAD, time, and latency.
void SendAbMsg(unsigned int id, const SampleArrayLarge& samp);

/// Send 'end' to host, with latencies, bins counts, and histogram
void SendEndMsg(const Sampler& sampler, const char* range,
                const std::array<unsigned, report::kHistLen>& hist_counts,
                const char* histogram);

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_MESSAGE_H_
