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
class DelayOffsetTargetTest : public ::testing::Test {
 protected:
  // Interval Hz and counts
  const float in_monitor_refresh_hz = 100;  // 10,000 us interval
  const size_t in_sub_intervals = 10;       // 1,000 us sub interval
  const size_t in_passes = 4;               // 250 us pass offset

  BoardFake board = BoardFake(5);
  RefreshDelay delay{board, in_monitor_refresh_hz, in_passes, in_sub_intervals};
};

/// Test:
TEST_F(DelayOffsetTargetTest, SimpleForward) {
  // Set a simple time and start
  board.delayMicroseconds(Microseconds(3'000));  // start don't affect test
  delay.SetStart();

  // Check OffsetTarget at interval start is 0
  EXPECT_EQ(delay.OffsetTarget(0, 0).count(), 0u)
      << "OffsetTarget is not zero at the start of the interval";

  // Check OffsetTarget second sub interval is 1,000
  EXPECT_EQ(delay.OffsetTarget(0, 1).count(), 1'000u)
      << "OffsetTarget is not 1,000 us at the second sub interval";

  // Check OffsetTarget at interval start is 0
  EXPECT_EQ(delay.OffsetTarget(1, 1).count(), 1'250u)
      << "OffsetTarget is not 1,250 us at the pass 1 of sub int 1";
}
