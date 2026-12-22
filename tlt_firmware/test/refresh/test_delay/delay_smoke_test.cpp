// Smoke test that RefreshDelay compiles and its API calls run.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "board/board.h"
#include "refresh/delay.h"
#include "refresh/lattice.h"

using typing_latency_tester::BoardFake;
using typing_latency_tester::RefreshDelay;
using typing_latency_tester::RefreshLattice;
using typing_latency_tester::impl::MicrosecondsF;

/// Test: Compiles and API calls run. No test of data or delays.
TEST(Delay, CompilesAndRuns) {
  // Just ensure it compiles and runs. No test of actual delay.
  BoardFake board = BoardFake(5);
  RefreshLattice lattice = RefreshLattice(MicrosecondsF{1'000'000.0 / 60});
  RefreshDelay delay = RefreshDelay(board, lattice, 4, 10);
  lattice.set_start(board.micros());
  std::ignore = delay.DelayUntil(0, 0);
  std::ignore = delay.DelayUntil(0, 1);
  std::ignore = delay.OffsetTarget(0, 1);
}
