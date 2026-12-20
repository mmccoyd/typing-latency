// Test report::Summarize over a run with transitions missing their latency
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include <numeric>
#include <string>

#include "report/final.h"
#include "sampler.h"

using typing_latency_tester::Sampler;
using typing_latency_tester::impl::SpanMs;
using typing_latency_tester::report::kHistLen;
using typing_latency_tester::report::Summarize;

/// Test: The range, median, and bins cover only the latencies present.
TEST(Summarize, SkipsMissingLatencies) {
  // Three latencies, 25, 31, and 47 ms; the rest missing
  Sampler::Latencies latencies{};
  latencies[0] = SpanMs{31};
  latencies[2] = SpanMs{47};
  latencies[5] = SpanMs{25};

  const auto summary = Summarize(latencies);

  EXPECT_EQ(summary.latency_count, 3u);
  EXPECT_EQ(std::string(summary.range.data(), summary.range.size()),
            " 25  31  47");
  EXPECT_EQ(summary.hist_counts[2], 1u);
  EXPECT_EQ(summary.hist_counts[3], 1u);
  EXPECT_EQ(summary.hist_counts[4], 1u);
  EXPECT_EQ(std::accumulate(summary.hist_counts.begin(),
                            summary.hist_counts.end(), 0u),
            3u);
}

/// Test: With no latency at all, the range is dashes and the bins zero.
///
/// The histogram is blank, with no division by the zero top bin.
TEST(Summarize, NoLatencies) {
  const Sampler::Latencies latencies{};

  const auto summary = Summarize(latencies);

  EXPECT_EQ(summary.latency_count, 0u);
  EXPECT_EQ(std::string(summary.range.data(), summary.range.size()),
            "--- --- ---");
  for (const auto count : summary.hist_counts) {
    EXPECT_EQ(count, 0u);
  }
  EXPECT_EQ(std::string(summary.hist.data(), summary.hist.size()),
            std::string(kHistLen, ' '));
}
