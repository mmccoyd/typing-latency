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

/// Latency span in ms of each bin
///
/// uint64_t to divide the 64-bit latency count without a width mismatch,
/// despite the 32-bit platform.
constexpr uint64_t kHistBinSize = 10;
/// Characters to represent heights of histogram within each bin
constexpr std::array<char, 10> kHistLevelChars{
    ' ', '1', '2', '3', '4',
    '5', '6', '7', '8', '9'};  // NOLINT(whitespace/indent_namespace)

// Processing and output

std::array<impl::Milliseconds, kABTransitionsToTime> sorted_lat;
std::array<unsigned, kHistLen> hist_counts;  /// Latencies per bin
std::array<char, kHistLen + 1> hist_out;     /// Final output chars hist
// Buffer for "xxx xxx xxx" null terminated, size 12 = 3*3 + 2 + 1
std::array<char, 12> range_out;  /// Final output chars range
}  // namespace

void UpdateCommon(const Sampler& sampler) {
  // Range of Min Median Max
  sorted_lat = sampler.GetLatencies();
  std::sort(sorted_lat.begin(), sorted_lat.end());

  // Median: average the two middle samples on even N (floored via integer
  // division), single middle on odd N.
  // Matches a host `int(np.median(...))`, which truncates toward zero.
  constexpr auto kN = kABTransitionsToTime;
  impl::Milliseconds median_lat{0};
  if constexpr (kN % 2 == 0) {
    median_lat = (sorted_lat[kN / 2 - 1] + sorted_lat[kN / 2]) / 2;
  } else {
    median_lat = sorted_lat[kN / 2];
  }
  // Clamp all three to a 3-digit range so the %3u directives can never
  // overflow the 12-byte buffer. Latencies >=1000 ms are already mangled
  // by this format (per the comment below); clamping gives clean "999"
  // displays instead and satisfies -Wformat-truncation.
  const auto clamp_3u = [](uint64_t v) {
    return static_cast<unsigned int>(std::min<uint64_t>(v, 999u));
  };

  // Format "xxx xxx xxx" null terminated
  // Latency of one second or higher displays as "999"
  std::snprintf(
      range_out.data(), range_out.size(), "%3u %3u %3u",
      clamp_3u(sorted_lat[0].count()), clamp_3u(median_lat.count()),
      clamp_3u(sorted_lat[sorted_lat.size() - 1].count()));
  range_out[range_out.size() - 1] = 0;

  // Histogram bin counts
  std::fill(hist_counts.begin(), hist_counts.end(), 0);
  for (auto& latency : sampler.GetLatencies()) {
    // Bin the latency, clamping anything past the last bin into it.
    auto bin = std::min(latency.count() / kHistBinSize, kHistLen - 1);
    ++hist_counts[bin];
  }

  // Histogram: max bin
  auto max = *std::max_element(hist_counts.begin(), hist_counts.end());
  // Histogram: output chars
  std::transform(hist_counts.begin(), hist_counts.end(), hist_out.begin(),
                 [&max](unsigned count) {
                   unsigned level =
                       (count * (kHistLevelChars.size() - 1)) / max;
                   char out = kHistLevelChars[level];
                   if (level == 0 && count > 0) {
                     out = '_';
                   }
                   return out;
                 });
  hist_out[hist_out.size() - 1] = 0;
}

const char* GetRange() { return range_out.data(); }
const char* GetHistogram() { return hist_out.data(); }

void SendTypedReport(Board& board, const Sampler& sampler) {
  board.Type(GetRange());
  board.Type(" |");
  board.Type(GetHistogram());
  board.Type("| ");

  // Brightness ranges A B from pretest
  if (false) {
    board.Type("A:");
    sampler.GetBaseline().min_max_a.TypeShort(board);
    board.Type(" B:");
    sampler.GetBaseline().min_max_b.TypeShort(board);
  }
}

void SendSerialReport(Board& board, TltPrint& serial_cdc,
                      const Sampler& sampler) {
  SendEndMsg(board, serial_cdc, sampler, GetRange(), hist_counts,
             GetHistogram());
}
}  // namespace typing_latency_tester::report
