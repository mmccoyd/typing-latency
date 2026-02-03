// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "message.h"

#include <Adafruit_USBD_CDC.h>

#include "board/board.h"
#include "config.h"

namespace typing_latency_tester {

namespace {
/// Send message opening '{' and type field
void SendHeader(const char* type) {
  // type
  board.println("{");
  board.print(R"(    "type": ")");
  board.print(type);
  board.println(R"(",)");
}

/// Send message timestamp field and closing '}'
///
/// Timestamp is the last field as host parses full JSON before giving it
/// to the application core. So timestamp last makes its difference from
/// host time more predictable.
void SendFooter() {
  board.print(R"(    "device_message_μs": )");
  board.print(board.micros().count());
  board.println();
  board.println("}");
}
}  // namespace

void SendPreStartMsg() {
  SendHeader("pre_start");
  SendFooter();
}

void SendStartMsg(const Pattern& pattern, const SampleArraySmall& base_a,
                  const SampleArraySmall& base_b, const Baseline& baseline) {
  SendHeader("start");

  board.print(R"(    "pattern": ")");
  board.print(pattern.Name());
  board.println(R"(",)");

  base_a.PrintBright(Serial, "base_a_bright");
  board.println(",");

  base_b.PrintBright(Serial, "base_b_bright");
  board.println(",");

  board.print(R"(    "separation": )");
  baseline.SerialShort();
  board.println(",");

  board.print(R"(    "tester_board": ")");
  board.print(kBoardName);
  board.println(R"(",)");

  SendFooter();
}

void SendAbMsg(unsigned int id, const SampleArrayLarge& samp) {
  SendHeader("ab");

  board.print(R"(    "id": )");
  board.print(id);
  board.println(",");

  samp.Print(Serial);

  SendFooter();
}

void SendEndMsg(const Sampler& sampler, const char* range,
                const std::array<unsigned, report::kHistLen>& hist_counts,
                const char* histogram) {
  SendHeader("end");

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
  board.println(R"(",)");

  SendFooter();
}

}  // namespace typing_latency_tester
