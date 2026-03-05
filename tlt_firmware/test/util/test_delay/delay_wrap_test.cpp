// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "board/board.h"
#include "data_types.h"
#include "util/refresh_delay.h"

using typing_latency_tester::BoardFake;
using typing_latency_tester::RefreshDelay;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::Milliseconds;

/// Set Board, and Delay. Plus input: Hz, passes, and sub intervals.
class DelayWrapTest : public ::testing::Test {
 protected:
  // Interval Hz and counts
  const float in_monitor_refresh_hz = 100;  // 10,000 us interval
  const size_t in_sub_intervals = 10;       // 1,000 us sub interval
  const size_t in_passes = 4;               // 250 us pass offset

  BoardFake board = BoardFake(5);
  RefreshDelay delay{board, in_monitor_refresh_hz, in_passes, in_sub_intervals};
};

TEST_F(DelayWrapTest, InitialAsExpect) {
  // Test that delay works even when micros() wraps around.

  const auto start_delay = Microseconds(0xFFFF'FFFFull - 200 + 1);
  const auto expected_end_micros = Microseconds(800);

  // Move clock to just before where it will wrap to zero
  board.delayMicroseconds(start_delay);
  delay.SetStart();

  // Test delay(0, 0) target is 0, final is start_time
  auto target = delay.DelayUntil(0, 0);
  EXPECT_EQ(target.count(), 0) << "DelayUntil target is not zero";
  Microseconds get_initial = board.micros();
  EXPECT_EQ(get_initial.count(), start_delay.count());

  // Delay until the next sub interval, which will wrap, check
  auto target2 = delay.DelayUntil(0, 1);
  EXPECT_EQ(target2.count(), 1'000) << "DelayUntil target is not 1000";
  Microseconds end_micros = board.micros();
  EXPECT_EQ(end_micros.count(), expected_end_micros.count())
      << "DelayUntil did not get us to the expected time after wrap";
}
