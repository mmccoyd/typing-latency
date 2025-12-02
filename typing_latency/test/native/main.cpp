// Dummy main for native build
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board/log.h"
#include "system/error_out.h"

int main(int argc, char** argv) {
  (void)argc;
  (void)argv;

  typing_latency_tester::log::trace("get_time() returned foo");
  return 0;
}
