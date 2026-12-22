// Dummy main to smoke test native build.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <cstdint>
#include <cstdio>
#include <span>
#include <tuple>

#include "board/board.h"

/// A simple main, similar to gtest's, to smoke test building common code.
int main() {
  // Build up dependencies in baby steps.

  // Use <cstdio>
  std::printf("Hello world! native main()\n");

  // Use tlt_native board.h
  typing_latency_tester::BoardFake board(5);
  auto time_val = board.micros();
  std::ignore = time_val;

  uint16_t read = 0;
  auto copied = board.CopyReads(time_val, std::span{&read, 1});
  std::ignore = copied;

  // Init ArduinoLog with our own Print implementation
  // auto print_fake = PrintFake();
  // Log.begin(LOG_LEVEL_NOTICE, &print_fake);

  // typing_latency_tester::log::trace("get_time() returned foo");
  return 0;
}
