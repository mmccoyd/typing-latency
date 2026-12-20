// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "report/final.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <optional>
#include <string_view>

#include "config.h"
#include "report/message.h"

namespace typing_latency_tester::report {

namespace {
// Parameters

/// Latency span of each bin.
constexpr impl::SpanMs kHistBinSize{10};
/// Characters to represent heights of histogram within each bin.
constexpr std::array<char, 10> kHistLevelChars{
    ' ', '1', '2', '3', '4',
    '5', '6', '7', '8', '9'};  // NOLINT(whitespace/indent_namespace)
/// Top index into kHistLevelChars.
constexpr unsigned kHistTopLevel = kHistLevelChars.size() - 1;
}  // namespace

LatencySummary Summarize(const Sampler::Latencies& latencies) {
  LatencySummary summary{};

  // The latencies present, sorted; a transition with none is left out
  std::array<impl::SpanMs, kABTransitionsToTime> sorted_lat{};
  size_t n = 0;
  for (const auto& latency : latencies) {
    if (latency) {
      sorted_lat[n++] = *latency;
    }
  }
  std::sort(sorted_lat.begin(), sorted_lat.begin() + n);
  summary.latency_count = n;

  // Format "xxx xxx xxx", or the same width of dashes with no latency to
  // range over, into a local buffer with a slot for `snprintf`'s terminator
  std::array<char, kRangeLen + 1> range;
  if (n == 0) {
    std::snprintf(range.data(), range.size(), "--- --- ---");
  } else {
    // Median: average the two middle latencies on even n (floored via
    // integer division), single middle on odd n.
    // Matches a host `int(np.median(...))`, which truncates toward zero.
    const impl::SpanMs median_lat =
        n % 2 == 0 ? (sorted_lat[n / 2 - 1] + sorted_lat[n / 2]) / 2
                   : sorted_lat[n / 2];
    // Clamp all three to a 3-digit range so the %3u directives can never
    // overflow the buffer. Latencies >=1000 ms would be mangled
    // by this format; clamping gives clean "999" displays instead and
    // satisfies -Wformat-truncation.
    const auto clamp_3u = [](uint32_t v) {
      return static_cast<unsigned int>(std::min<uint32_t>(v, 999u));
    };
    std::snprintf(range.data(), range.size(), "%3u %3u %3u",
                  clamp_3u(sorted_lat[0].count()), clamp_3u(median_lat.count()),
                  clamp_3u(sorted_lat[n - 1].count()));
  }
  // The summary keeps the text alone
  std::copy_n(range.begin(), kRangeLen, summary.range.begin());

  // Histogram bin counts
  auto& hist_counts = summary.hist_counts;
  for (size_t i = 0; i < n; ++i) {
    // Bin the latency, clamping anything past the last bin into it.
    // Dividing the two spans gives a plain bin index.
    const auto bin =
        std::min<size_t>(sorted_lat[i] / kHistBinSize, kHistLen - 1);
    ++hist_counts[bin];
  }

  // Histogram: max bin, at least 1 so no latencies leaves every bin blank
  // rather than dividing by zero
  const auto max = std::max(1u, *std::ranges::max_element(hist_counts));
  // Histogram: output chars
  auto& hist = summary.hist;
  std::ranges::transform(hist_counts, hist.begin(), [&max](unsigned count) {
    unsigned level = (count * kHistTopLevel) / max;
    char out = kHistLevelChars[level];
    if (level == 0 && count > 0) {
      out = '_';
    }
    return out;
  });

  return summary;
}

void SendTypedReport(Board& board, const LatencySummary& summary) {
  board.Type(std::string_view{summary.range.data(), summary.range.size()});
  board.Type(" |");
  board.Type(std::string_view{summary.hist.data(), summary.hist.size()});
  board.Type("| ");
}

void SendSerialReport(Board& board, TltPrint& serial_cdc,
                      const Sampler& sampler, const LatencySummary& summary) {
  // With no latencies, the two display strings go out as null
  std::optional<std::string_view> range;
  std::optional<std::string_view> hist;
  if (summary.latency_count > 0) {
    range = std::string_view{summary.range.data(), summary.range.size()};
    hist = std::string_view{summary.hist.data(), summary.hist.size()};
  }
  SendEndMsg(board, serial_cdc, sampler, range, summary.hist_counts, hist);
}
}  // namespace typing_latency_tester::report
