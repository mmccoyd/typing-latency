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
class DelaySimpleTest : public ::testing::Test {
 protected:
  // Interval Hz and counts
  const float in_monitor_refresh_hz = 100;  // 10,000 us interval
  const size_t in_sub_intervals = 10;       // 1,000 us sub interval
  const size_t in_passes = 4;               // 250 us pass offset

  BoardFake board = BoardFake(5);
  RefreshDelay delay{board, in_monitor_refresh_hz, in_passes, in_sub_intervals};
};

/// Test: Delay to the first interval, a no-op
TEST_F(DelaySimpleTest, SimpleFirst) {
  // Set start 3,000
  board.delayMicroseconds(Microseconds(3'000));
  delay.SetStart();

  // Test delay(0, 0) target is 0, final is 3,000
  auto target = delay.DelayUntil(0, 0);
  EXPECT_EQ(target.count(), 0) << "DelayUntil target is not zero";

  auto now = board.micros();
  EXPECT_EQ(now.count(), 3'000)
      << "DelayUntil did not get us to the first interval time";
}

/// Test: Delay to the second interval.
TEST_F(DelaySimpleTest, SimpleSecond) {
  // Start at 3,000
  board.delayMicroseconds(Microseconds(3'000));
  delay.SetStart();
  // Move to 3,600, within first sub interval
  board.delayMicroseconds(Microseconds(600));

  // Check delay(0, 1) target is 1000, final is 4000
  auto target = delay.DelayUntil(0, 1);
  EXPECT_EQ(target.count(), 1'000) << "DelayUntil target is not 1000";

  Microseconds now = board.micros();
  EXPECT_EQ(now.count(), 4'000)
      << "DelayUntil did not get us to the second interval time";
}
