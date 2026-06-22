// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "data_types.h"
#include "delay_fixture.h"

using typing_latency_tester::Delay100HzFixture;
using typing_latency_tester::impl::Microseconds;

/// Extends Delay100HzFixture with a known start_time used by every test
class DelayOffsetOf100HzTest : public Delay100HzFixture {
 protected:
  const Microseconds start_time{3'000};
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
  EXPECT_EQ(delay.OffsetOf(Microseconds(3'600)).count(), 600)
      << "OffsetOf is not 600 us at 3,600 us";
}

/// Test: Second interval
TEST_F(DelayOffsetOf100HzTest, SecondInterval) {
  board.delayMicroseconds(start_time);
  delay.SetStart();

  // Check OffsetOf at 13,600 us is 600 us
  EXPECT_EQ(delay.OffsetOf(Microseconds(13'600)).count(), 600)
      << "OffsetOf is not 600 us at 13,600 us";
}

/// Test: Offsets at high uptime, above the 32-bit range
TEST_F(DelayOffsetOf100HzTest, HighUptime) {
  // Start the clock above the 32-bit range
  const Microseconds start{0x1'0000'0000ull + 3'000};
  board.delayMicroseconds(start);
  delay.SetStart();
  ASSERT_GT(board.micros().count(), 0xFFFF'FFFFull)
      << "clock did not exceed the 32-bit range — Microseconds is not 64-bit";

  // Offset partway into the interval
  EXPECT_EQ(delay.OffsetOf(start + Microseconds(300)).count(), 300)
      << "OffsetWithin is not 300 us at start + 300 us";

  // Offset further into the interval
  EXPECT_EQ(delay.OffsetOf(start + Microseconds(3'600)).count(), 3'600)
      << "OffsetWithin is not 3,600 us at start + 3,600 us";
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
