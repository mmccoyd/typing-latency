// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "message.h"

#include "board/board.h"

namespace typing_latency_tester {

void SendMsgPreStart() {
  board.println("\n---");
  board.println("type: pre_start");
  board.println("...");
}

}  // namespace typing_latency_tester
