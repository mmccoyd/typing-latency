// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "board/board.h"
#include "util/refresh_delay.h"

using typing_latency_tester::BoardFake;
using typing_latency_tester::RefreshDelay;

/// Test: Compiles and API calls run. No test of data or delays.
TEST(Delay, CompilesAndRuns) {
  // Just ensure it compiles and runs. No test of actual delay.
  BoardFake board = BoardFake(5);
  RefreshDelay delay = RefreshDelay(board, 1'000'000.0 / 60, 4, 10);
  delay.SetStart();
  std::ignore = delay.GetStartTime();
  std::ignore = delay.DelayUntil(0, 0);
  std::ignore = delay.DelayUntil(0, 1);
  std::ignore = delay.OffsetOf(board.micros());
}
