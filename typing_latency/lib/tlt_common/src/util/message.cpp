// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "message.h"

#include "board/board.h"

namespace typing_latency_tester {

void SendMsgPreStart() {
  board.println("{");
  board.println(R"(    "type": "pre_start")");
  board.println("}");
}

void SendMsgStart(const SampleArraySmall& base_a,
                  const SampleArraySmall& base_b, const Probe& probe,
                  const Pattern& pattern) {
  board.println("{");

  board.println(R"(    "type": "start",)");

  board.print(R"(    "pattern": ")");
  board.print(pattern.Name());
  board.println(R"(",)");

  base_a.PrintBright("base-a-bright");
  board.println(",");

  base_b.PrintBright("base-b-bright");
  board.println(",");

  board.print(R"(    "separation": )");
  probe.SerialShort();
  board.println();

  board.println("}");
}

void SendMsgAB(const SampleArrayLarge& samp) {
  board.println("{");

  board.println(R"(    "type": "ab",)");

  samp.Print();

  board.println("}");
}

}  // namespace typing_latency_tester
