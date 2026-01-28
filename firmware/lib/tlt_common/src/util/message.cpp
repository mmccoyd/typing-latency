// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "message.h"

#include <Adafruit_USBD_CDC.h>

#include "board/board.h"

namespace typing_latency_tester {

void SendPreStartMsg() {
  board.println("{");
  board.println(R"(    "type": "pre_start")");
  board.println("}");
}

void SendStartMsg(const Pattern& pattern, const SampleArraySmall& base_a,
                  const SampleArraySmall& base_b, const Probe& probe) {
  board.println("{");

  board.println(R"(    "type": "start",)");

  board.print(R"(    "pattern": ")");
  board.print(pattern.Name());
  board.println(R"(",)");

  base_a.PrintBright(Serial, "base-a-bright");
  board.println(",");

  base_b.PrintBright(Serial, "base-b-bright");
  board.println(",");

  board.print(R"(    "separation": )");
  probe.SerialShort();
  board.println();

  board.println("}");
}

void SendAbMsg(const SampleArrayLarge& samp) {
  board.println("{");

  board.println(R"(    "type": "ab",)");

  samp.Print();

  board.println("}");
}

void SendEndMsg(const Sampler& sampler, const char* range,
                const std::array<unsigned, report::kHistLen>& hist_counts,
                const char* histogram) {
  board.println("{");

  board.println(R"(    "type": "end",)");

  // Latencies
  board.print(R"(    "latencies": [)");
  const auto last = Sampler::cycles_ - 1;
  for (int i = 0; i < Sampler::cycles_; ++i) {
    board.print(sampler.GetLatencies()[i].count());
    if (i < last) {
      board.print(", ");
    }
  }
  board.println("],");

  // Range string as typed to user
  board.print(R"(    "min_median_max": ")");
  board.print(range);
  board.println(R"(",)");

  // Histogram bins
  board.print(R"(    "bin_counts": [ )");
  const auto last_bin = report::kHistLen - 1;
  auto index = 0u;
  for (auto c : hist_counts) {
    board.print(c);
    if (index < last_bin) {
      board.print(", ");
    }
    ++index;
  }
  board.println("],");

  // Histogram string
  board.print(R"(    "histogram": ")");
  board.print(histogram);
  board.println(R"(")");

  board.println("}");
}

}  // namespace typing_latency_tester
