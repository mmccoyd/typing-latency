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
  SerialTinyUSB.println("{");
  SerialTinyUSB.print(R"(    "type": ")");
  SerialTinyUSB.print(type);
  SerialTinyUSB.println(R"(",)");
}

/// Send message timestamp field and closing '}'
///
/// Timestamp is the last field as host parses full JSON before giving it
/// to the application core. So timestamp last makes its difference from
/// host time more predictable.
void SendFooter() {
  SerialTinyUSB.print(R"(    "device_message_μs": )");
  SerialTinyUSB.print(board.micros().count());
  SerialTinyUSB.println();
  SerialTinyUSB.println("}");
}
}  // namespace

void SendPreStartMsg() {
  SendHeader("pre_start");
  SendFooter();
}

void SendStartMsg(const Pattern& pattern, const SampleArraySmall& base_a,
                  const SampleArraySmall& base_b, const Baseline& baseline) {
  SendHeader("start");

  SerialTinyUSB.print(R"(    "pattern": ")");
  SerialTinyUSB.print(pattern.Name());
  SerialTinyUSB.println(R"(",)");

  base_a.PrintBright(SerialTinyUSB, "base_a_bright");
  SerialTinyUSB.println(",");

  base_b.PrintBright(SerialTinyUSB, "base_b_bright");
  SerialTinyUSB.println(",");

  SerialTinyUSB.print(R"(    "separation": )");
  baseline.SerialShort();
  SerialTinyUSB.println(",");

  SerialTinyUSB.print(R"(    "tester_board": ")");
  SerialTinyUSB.print(kBoardName);
  SerialTinyUSB.println(R"(",)");

  SendFooter();
}

void SendAbMsg(unsigned int id, const SampleArrayLarge& samp) {
  SendHeader("ab");

  SerialTinyUSB.print(R"(    "id": )");
  SerialTinyUSB.print(id);
  SerialTinyUSB.println(",");

  samp.Print(SerialTinyUSB);

  SendFooter();
}

void SendEndMsg(const Sampler& sampler, const char* range,
                const std::array<unsigned, report::kHistLen>& hist_counts,
                const char* histogram) {
  SendHeader("end");

  // Latencies
  SerialTinyUSB.print(R"(    "latencies": [)");
  const auto last = Sampler::cycles_ - 1;
  for (int i = 0; i < Sampler::cycles_; ++i) {
    SerialTinyUSB.print(sampler.GetLatencies()[i].count());
    if (i < last) {
      SerialTinyUSB.print(", ");
    }
  }
  SerialTinyUSB.println("],");

  // Range string as typed to user
  SerialTinyUSB.print(R"(    "min_median_max": ")");
  SerialTinyUSB.print(range);
  SerialTinyUSB.println(R"(",)");

  // Histogram bins
  SerialTinyUSB.print(R"(    "bin_counts": [ )");
  const auto last_bin = report::kHistLen - 1;
  auto index = 0u;
  for (auto c : hist_counts) {
    SerialTinyUSB.print(c);
    if (index < last_bin) {
      SerialTinyUSB.print(", ");
    }
    ++index;
  }
  SerialTinyUSB.println("],");

  // Histogram string
  SerialTinyUSB.print(R"(    "histogram": ")");
  SerialTinyUSB.print(histogram);
  SerialTinyUSB.println(R"(",)");

  SendFooter();
}

}  // namespace typing_latency_tester
