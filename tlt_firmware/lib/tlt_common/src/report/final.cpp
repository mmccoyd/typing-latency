// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "report/final.h"

#include <algorithm>
#include <array>
#include <cstdio>

#include "config.h"
#include "report/message.h"

namespace typing_latency_tester::report {

namespace {
// Parameters

/// Latency span of each bin
constexpr impl::SpanMs kHistBinSize{10};
/// Characters to represent heights of histogram within each bin
constexpr std::array<char, 10> kHistLevelChars{
    ' ', '1', '2', '3', '4',
    '5', '6', '7', '8', '9'};  // NOLINT(whitespace/indent_namespace)
/// Top index into kHistLevelChars
constexpr unsigned kHistTopLevel = kHistLevelChars.size() - 1;
}  // namespace

LatencySummary Summarize(const Sampler& sampler) {
  LatencySummary summary{};

  // Range of Min Median Max, from a sorted copy of the latencies
  std::array<impl::SpanMs, kABTransitionsToTime> sorted_lat =
      sampler.GetLatencies();
  std::sort(sorted_lat.begin(), sorted_lat.end());

  // Median: average the two middle samples on even N (floored via integer
  // division), single middle on odd N.
  // Matches a host `int(np.median(...))`, which truncates toward zero.
  constexpr auto kN = kABTransitionsToTime;
  impl::SpanMs median_lat{0};
  if constexpr (kN % 2 == 0) {
    median_lat = (sorted_lat[kN / 2 - 1] + sorted_lat[kN / 2]) / 2;
  } else {
    median_lat = sorted_lat[kN / 2];
  }
  // Clamp all three to a 3-digit range so the %3u directives can never
  // overflow the 12-byte buffer. Latencies >=1000 ms are already mangled
  // by this format (per the comment below); clamping gives clean "999"
  // displays instead and satisfies -Wformat-truncation.
  const auto clamp_3u = [](uint32_t v) {
    return static_cast<unsigned int>(std::min<uint32_t>(v, 999u));
  };

  // Format "xxx xxx xxx" null terminated, size 12 = 3*3 + 2 + 1
  // Latency of one second or higher displays as "999"
  auto& range = summary.range;
  std::snprintf(range.data(), range.size(), "%3u %3u %3u",
                clamp_3u(sorted_lat[0].count()), clamp_3u(median_lat.count()),
                clamp_3u(sorted_lat[sorted_lat.size() - 1].count()));
  range[range.size() - 1] = 0;

  // Histogram bin counts
  auto& hist_counts = summary.hist_counts;
  for (auto& latency : sampler.GetLatencies()) {
    // Bin the latency, clamping anything past the last bin into it.
    // Dividing the two spans gives a plain bin index.
    const auto bin = std::min<size_t>(latency / kHistBinSize, kHistLen - 1);
    ++hist_counts[bin];
  }

  // Histogram: max bin
  auto max = *std::max_element(hist_counts.begin(), hist_counts.end());
  // Histogram: output chars
  auto& hist = summary.hist;
  std::transform(hist_counts.begin(), hist_counts.end(), hist.begin(),
                 [&max](unsigned count) {
                   unsigned level = (count * kHistTopLevel) / max;
                   char out = kHistLevelChars[level];
                   if (level == 0 && count > 0) {
                     out = '_';
                   }
                   return out;
                 });
  hist[hist.size() - 1] = 0;

  return summary;
}

void SendTypedReport(Board& board, const LatencySummary& summary) {
  board.Type(summary.range.data());
  board.Type(" |");
  board.Type(summary.hist.data());
  board.Type("| ");
}

void SendSerialReport(Board& board, TltPrint& serial_cdc,
                      const Sampler& sampler, const LatencySummary& summary) {
  SendEndMsg(board, serial_cdc, sampler, summary.range.data(),
             summary.hist_counts, summary.hist.data());
}
}  // namespace typing_latency_tester::report
