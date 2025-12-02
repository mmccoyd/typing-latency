// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "report.h"

#include <algorithm>
#include <array>
#include <cstdio>

namespace typing_latency_tester {
namespace report {

namespace {
// Parameters

/// Latency span in ms of each bin
constexpr auto kHistBinSize = 10lu;
/// Characters to represent heights of histogram within each bin
constexpr std::array<char, 10> kHistLevelChars{
    ' ', '1', '2', '3', '4',
    '5', '6', '7', '8', '9'};  // NOLINT(whitespace/indent_namespace)

// Processing and output

std::array<impl::Milliseconds, Sampler::cycles_> sorted_lat;
std::array<unsigned, kHistLen> hist_counts;  /// Latencies per bin
std::array<char, kHistLen + 1> hist_out;     /// Final output chars hist
std::array<char, 12> range_out;              /// Final output chars range
}  // namespace

void UpdateCommon(const Sampler& sampler) {
  // Range of Min Median Max
  sorted_lat = sampler.GetLatencies();
  std::sort(sorted_lat.begin(), sorted_lat.end());
  std::snprintf(range_out.data(), range_out.size(),
                "%3lu %3lu %3lu",  // size 14 = 3*3 + 2 + 1
                sorted_lat[0].count(),
                sorted_lat[sorted_lat.size() / 2].count(),
                sorted_lat[sorted_lat.size() - 1].count());
  range_out[range_out.size() - 1] = 0;

  // Histogram bin counts
  std::fill(hist_counts.begin(), hist_counts.end(), 0);
  for (auto& latency : sampler.GetLatencies()) {
    auto bin = std::min(latency.count() / kHistBinSize, kHistLen - 1);
    ++hist_counts[bin];
  }
  // Debug
  board.print("counts:");
  for (auto c : hist_counts) {
    board.print(c);
    board.print(" ");
  }
  board.println();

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

void SendTypedReport(const Sampler& sampler) {
  board.type(GetRange());
  board.type(" |");
  board.type(GetHistogram());
  board.type("| ");

  // Brightness ranges A B from pretest
  if (false) {
    board.type("A:");
    sampler.GetProbe().min_max_a.TypeShort();
    board.type(" B:");
    sampler.GetProbe().min_max_b.TypeShort();
  }
}

void SendSerialReport(const Sampler& sampler) {
  board.println("Report");
  // Serial: Print the data and the latencies
  board.println("Last AB transition");
  // Data
  sampler.GetArrayLast().Print();
  // Latencies
  board.print("Latencies as collected: ");
  for (int i = 0; i < Sampler::cycles_; ++i) {
    board.print(sampler.GetLatencies()[i].count());
    board.print(" ");
  }
  board.println();

  board.print("Min Median Max: ");
  board.println(GetRange());
  board.print("Histogram: |");
  board.print(GetHistogram());
  board.print("| ");

  // Brightness ranges A B from pretest
  if (false) {
    board.type("A:");
    sampler.GetProbe().min_max_a.TypeShort();
    board.type(" B:");
    sampler.GetProbe().min_max_b.TypeShort();
  }

  board.println();
}
}  // namespace report
}  // namespace typing_latency_tester
