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
class DelayOffsetOf100HzTest : public ::testing::Test {
 protected:
  // Interval Hz and counts
  const float in_monitor_refresh_hz = 100;  // 10,000 us interval
  const size_t in_sub_intervals = 10;       // 1,000 us sub interval
  const size_t in_passes = 4;               // 250 us pass offset

  const Microseconds start_time{3'000};

  BoardFake board = BoardFake(5);
  RefreshDelay delay{board, in_monitor_refresh_hz, in_passes, in_sub_intervals};
};

/// Test: First interval
TEST_F(DelayOffsetOf100HzTest, FirstInterval) {
  // Set a simple time and start
  board.delayMicroseconds(start_time);
  delay.SetStart();

  // Check OffsetOf at interval start is 0
  EXPECT_EQ(delay.OffsetOf(board.micros()).count(), 0)
      << "OffsetOf is not zero at the start of the interval";

  // Check OffsetOf at 3,600 us is 600 us
  EXPECT_EQ(delay.OffsetOf(start_time + Microseconds(600)).count(), 600)
      << "OffsetOf is not 600 us at 3,600 us";
}

/// Test: Second interval
TEST_F(DelayOffsetOf100HzTest, SecondInterval) {
  auto start_time = Microseconds(3'000);

  board.delayMicroseconds(start_time);
  delay.SetStart();

  // Check OffsetOf at 13,600 us is 600 us
  EXPECT_EQ(delay.OffsetOf(Microseconds(13'600)).count(), 600)
      << "OffsetOf is not 600 us at 13,600 us";
}

/// Test: Wrapped Offsets
TEST_F(DelayOffsetOf100HzTest, ThroughWrap) {
  // Set time to just before wrap, and start
  const Microseconds start{0xFFFF'FFFF - 3'000 + 1};
  board.delayMicroseconds(Microseconds(start));
  delay.SetStart();

  // Check offset before wrap
  EXPECT_EQ(delay.OffsetOf(start + Microseconds(300)).count(), 300)
      << "OffsetWithin is not 300 us at start + 300 us";

  // Check offset after wrap
  EXPECT_EQ(delay.OffsetOf(start + Microseconds(3'600)).count(), 3'600)
      << "OffsetWithin is not 600 us at start + 3,600 us";
}

/// Test: Fourth interval, three intervals later.
/// Interger math still works with nice 10,000 us interval width.
TEST_F(DelayOffsetOf100HzTest, FourthInterval) {
  board.delayMicroseconds(start_time);
  delay.SetStart();

  // Advance time by three intervals, which is an exact us.
  auto new_time = start_time + Microseconds(30'000);

  // Check OffsetOf at start is 0 us
  EXPECT_EQ(delay.OffsetOf(new_time).count(), 0)
      << "OffsetOf is not zero at the start of the fourth interval";
}

/// Test: Seventh interval, six intervals later.
TEST_F(DelayOffsetOf100HzTest, SeventhInterval) {
  board.delayMicroseconds(start_time);
  delay.SetStart();

  // Advance time by six intervals, which is an exact us.
  auto new_time = start_time + Microseconds(60'000);

  // Check OffsetOf at start is 0 us
  EXPECT_EQ(delay.OffsetOf(new_time).count(), 0)
      << "OffsetOf is not zero at the start of the seventh interval";
}