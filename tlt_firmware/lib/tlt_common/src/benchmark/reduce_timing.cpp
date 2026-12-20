// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "benchmark/reduce_timing.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <tuple>

#include "benchmark/stats.h"
#include "data_types.h"
#include "sample/ms_window.h"

namespace typing_latency_tester::impl {

namespace {
/// Ms windows reduced for the timing benchmark.
constexpr uint32_t kTimedWindows = 8;
/// How far back the timed windows start.
///
/// Well inside the ring's 16 ms, so every read is there and no window blocks.
constexpr SpanMs kTimedLead{10};
/// Raw reads shown from the first timed window.
///
/// Enough to see the sensor's level and noise by eye.
constexpr size_t kRawReadsShown = 100;
}  // namespace

void RunReduceTiming(Board& board, TltPrint& out) {
  // Only the copy and the reduction are in the time. The report can run
  // right after the stream starts, so first let the lead's worth of reads
  // land.
  board.delay(kTimedLead + SpanMs{2});
  const Microseconds reference = board.micros() - kTimedLead;

  // Raw reads from the first window, 12 bits with bit 15 where the ADC
  // flagged the read
  std::array<uint16_t, kRawReadsShown> raw;
  const auto copied = board.CopyReads(reference, raw);
  if (copied.has_value()) {
    out.print(R"(    "Sensor readings": ")");
    for (const uint16_t read : raw) {
      out.print(static_cast<uint32_t>(read));
      out.print(" ");
    }
    out.println("\",");
  } else {
    out.print(R"(    "Sensor readings error": )");
    out.print(static_cast<int32_t>(copied.error()));
    out.println(",");
  }

  // Warm the caches on the first window untimed, so the figures compare
  // with the warm ones in the notes: cold, the 2040 read 100 μs higher
  std::ignore = ReduceMs(board, reference, 0);

  // Time each window; the last one's median says the reads were real
  Stats took;
  RawBright median{0};
  for (uint32_t n = 0; n < kTimedWindows; ++n) {
    const auto start_micros = board.micros();
    const auto window = ReduceMs(board, reference, n);
    const auto took_us =
        std::chrono::duration_cast<SpanUs>(board.micros() - start_micros);
    if (!window.has_value()) {
      out.print(R"(    "ReduceMs error, at window": ")");
      out.print(static_cast<int32_t>(window.error()));
      out.print(" ");
      out.print(n);
      out.println("\",");
      break;
    }
    took.Add(took_us);
    median = window->sample.median();
  }
  if (took.count > 0) {
    out.print(R"(    "ReduceMs min, mean, max over )");
    out.print(took.count);
    out.print(R"( ms, μs": ")");
    took.Print(out);
    out.println("\",");
    out.print(R"(    "ReduceMs last median": )");
    out.print(median.value());
    out.println(",");
  }
}

}  // namespace typing_latency_tester::impl
