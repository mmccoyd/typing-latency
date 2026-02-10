// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "message.h"

#include "config.h"

namespace typing_latency_tester {

namespace {
/// Send message opening '{' and type field
void SendHeader(Print& cdc, const char* type) {
  // type
  cdc.println("{");
  cdc.print(R"(    "type": ")");
  cdc.print(type);
  cdc.println(R"(",)");
}

/// Send message timestamp field and closing '}'
///
/// Timestamp is the last field as host parses full JSON before giving it
/// to the application core. So timestamp last makes its difference from
/// host time more predictable.
void SendFooter(const Board& board, Print& cdc) {
  cdc.print(R"(    "device_message_μs": )");
  cdc.print(board.micros().count());
  cdc.println();
  cdc.println("}");
}
}  // namespace

void SendPreStartMsg(const Board& board, Print& cdc) {
  SendHeader(cdc, "pre_start");
  SendFooter(board, cdc);
}

void SendStartMsg(const Board& board, Print& cdc, const Pattern& pattern,
                  const SampleArraySmall& base_a,
                  const SampleArraySmall& base_b, const Baseline& baseline) {
  SendHeader(cdc, "start");

  cdc.print(R"(    "pattern": ")");
  cdc.print(pattern.Name());
  cdc.println(R"(",)");

  base_a.PrintBright(cdc, "base_a_bright");
  cdc.println(",");

  base_b.PrintBright(cdc, "base_b_bright");
  cdc.println(",");

  cdc.print(R"(    "separation": )");
  baseline.SerialShort(cdc);
  cdc.println(",");

  cdc.print(R"(    "tester_board": ")");
  cdc.print(kBoardName);
  cdc.println(R"(",)");

  SendFooter(board, cdc);
}

void SendAbMsg(const Board& board, Print& cdc, unsigned int id,
               const HidTimes& hid_times, const SampleArrayLarge& samp) {
  SendHeader(cdc, "ab");

  cdc.print(R"(    "id": )");
  cdc.print(id);
  cdc.println(",");

  hid_times.PrintJson(cdc, true);

  samp.Print(cdc);

  SendFooter(board, cdc);
}

void SendEndMsg(const Board& board, Print& cdc, const Sampler& sampler,
                const char* range,
                const std::array<unsigned, report::kHistLen>& hist_counts,
                const char* histogram) {
  SendHeader(cdc, "end");

  // Latencies
  cdc.print(R"(    "latencies": [)");
  const auto last = kABTransitionsToTime - 1;
  for (int i = 0; i < kABTransitionsToTime; ++i) {
    cdc.print(sampler.GetLatencies()[i].count());
    if (i < last) {
      cdc.print(", ");
    }
  }
  cdc.println("],");

  // Range string as typed to user
  cdc.print(R"(    "min_median_max": ")");
  cdc.print(range);
  cdc.println(R"(",)");

  // Histogram bins
  cdc.print(R"(    "bin_counts": [ )");
  const auto last_bin = report::kHistLen - 1;
  auto index = 0u;
  for (auto c : hist_counts) {
    cdc.print(c);
    if (index < last_bin) {
      cdc.print(", ");
    }
    ++index;
  }
  cdc.println("],");

  // Histogram string
  cdc.print(R"(    "histogram": ")");
  cdc.print(histogram);
  cdc.println(R"(",)");

  SendFooter(board, cdc);
}

}  // namespace typing_latency_tester
