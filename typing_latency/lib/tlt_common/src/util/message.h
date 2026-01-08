// Functions to send JSON document messages to host
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "probe.h"
#include "report/report.h"
#include "sample_array.h"
#include "sampler.h"

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_MESSAGE_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_MESSAGE_H_

namespace typing_latency_tester {

/// Send 'pre_start' message, which is empty.
void SendMsgPreStart();

/// Send 'start' message, with pattern, base A and B samples and separation.
void SendMsgStart(const SampleArraySmall& base_a,
                  const SampleArraySmall& base_b, const Probe& probe,
                  const Pattern& pattern);

/// Send 'ab' message, with bright, MAD, time, and latency.
void SendMsgAB(const SampleArrayLarge& samp);

/// Send 'end' message, with latencies, bins counts, and histogram
void SendMsgEnd(const Sampler& sampler,

                const std::array<unsigned, report::kHistLen>& hist_counts,
                const char* range, const char* histogram);

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_MESSAGE_H_
