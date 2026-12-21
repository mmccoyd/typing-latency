// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "benchmark/board_metrics.h"

#include <array>
#include <cstdint>
#include <string_view>

#include "data_types.h"
#include "report/sample_print.h"
#include "sample/sample_array.h"

namespace typing_latency_tester::impl {

void PrintMicrosCallTime(Board& board, TltPrint& out) {
  // Array to store several timer samples in
  constexpr auto kMicroSampleCount = 101u;
  std::array<Microseconds, kMicroSampleCount> micro_samples;
  // Get the time and store
  for (auto& sample : micro_samples) {
    sample = board.micros();
  }
  // Total time
  auto total_micros = (micro_samples.back() - micro_samples.front()).count();
  // Average micros per call
  out.print(R"(    "Microseconds call and store avg over 100 times, ns": )");
  out.print(static_cast<uint32_t>(total_micros * 10));
  out.println(",");
}

void PrintStaticLineTime(Board& board, TltPrint& out) {
  constexpr auto kRepeatCount = 3;
  constexpr std::array<std::string_view, kRepeatCount> kLines{
      R"(    "skip static 1": 1,)",
      R"(    "skip static 2": 2,)",
      R"(    "skip static 3": 3,)",
  };
  auto start_micros = board.micros();
  for (const auto& line : kLines) {
    out.println(line);
  }
  auto end_micros = board.micros();
  out.print(R"(    "Static print line, μs": )");
  out.print(static_cast<uint32_t>((end_micros - start_micros).count() /
                                  kRepeatCount));
  out.println(",");
}

void PrintDynamicLineTime(Board& board, TltPrint& out) {
  constexpr auto kRepeatCount = 3;
  constexpr std::array<std::string_view, kRepeatCount> kHeaders{
      "    \"skip dynamic 1\": ",
      "    \"skip dynamic 2\": ",
      "    \"skip dynamic 3\": ",
  };
  auto start_micros = board.micros();
  for (const auto& header : kHeaders) {
    out.print(header);
    // Filler value to make the line dynamic; narrowed to hold the
    // timing on the same integer print path as the static lines.
    out.print(static_cast<uint32_t>(board.micros().count()));
    out.println(",");
  }
  auto end_micros = board.micros();
  auto average = (end_micros - start_micros).count() / kRepeatCount;
  out.print("    \"Dynamic print line, μs\": ");
  out.print(static_cast<uint32_t>(average));
  out.println(",");
}

void PrintSensorStream(Board& board, TltPrint& out) {
  out.println(R"(    "Sensor Stream": "15 ms, timed 1 ms apart.",)");
  auto start_micros = board.micros();
  auto samples_to_take = 15u;
  auto samples = SampleArraySmall(board, start_micros,
                                  [&samples_to_take](RawBright /*brightness*/) {
                                    --samples_to_take;
                                    return samples_to_take == 0;
                                  });
  PrintSamples(out, samples);
}

}  // namespace typing_latency_tester::impl
