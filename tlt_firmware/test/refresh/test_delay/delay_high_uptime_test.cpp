// Test RefreshDelay with the clock above the 32-bit range.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "board/board.h"
#include "data_types.h"
#include "refresh/delay.h"
#include "refresh/lattice.h"

using typing_latency_tester::BoardFake;
using typing_latency_tester::RefreshDelay;
using typing_latency_tester::RefreshLattice;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::MicrosecondsF;

/// Test: Delay lands correctly when the clock runs above the 32-bit range.
///
/// Starting above 2^32 only behaves correctly if Microseconds is genuinely
/// 64-bit end to end.
TEST(DelayHighUptime, SubIntervalAtHighUptime) {
  // 100 Hz fixture inlined: a single test at this Hz, no setup reuse
  BoardFake board{5};
  RefreshLattice lattice{MicrosecondsF{10'000.0}};
  RefreshDelay delay{board, lattice, 4, 10};

  // Start the clock above the 32-bit range and begin the delay
  const auto start_uptime = Microseconds(0x1'0000'0000ull + 3'000);
  board.AdvanceClock(start_uptime);
  lattice.set_start(board.micros());
  ASSERT_GT(board.micros().count(), 0xFFFF'FFFFull)
      << "clock did not exceed the 32-bit range — Microseconds is not 64-bit";

  // First subinterval target is 1,000, lands 1,000 μs after start
  auto target = delay.DelayUntil(0, 1);
  EXPECT_EQ(target.count(), 1'000u) << "DelayUntil target is not 1000";
  Microseconds sub_0 = board.micros();
  EXPECT_EQ(sub_0.count(), start_uptime.count() + 1'000);

  // Second subinterval target, one interval-tenth later, lands at 2,000 μs
  auto target2 = delay.DelayUntil(0, 2);
  EXPECT_EQ(target2.count(), 2'000u) << "DelayUntil target is not 2000";
  Microseconds end_micros = board.micros();
  EXPECT_EQ(end_micros.count(), start_uptime.count() + 2'000)
      << "DelayUntil did not land at the expected time at high uptime";
}
