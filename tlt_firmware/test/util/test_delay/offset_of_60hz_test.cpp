// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "data_types.h"
#include "delay_fixture.h"

using typing_latency_tester::Delay60HzFixture;
using typing_latency_tester::impl::Microseconds;

/// Extends Delay60HzFixture with a known start_time used by every test
class DelayOffsetOf60HzTest : public Delay60HzFixture {
 protected:
  const Microseconds start_time{3'000};
};

/// Test: First interval
TEST_F(DelayOffsetOf60HzTest, FirstInterval) {
  // Set a simple time and start
  board.delayMicroseconds(start_time);
  delay.SetStart();

  // Check OffsetOf at first interval start is 0
  EXPECT_EQ(delay.OffsetOf(board.micros()).count(), 0)
      << "OffsetOf is not zero at the start of the interval";

  // Check OffsetOf at 3,600 us is 600 us
  EXPECT_EQ(delay.OffsetOf(start_time + Microseconds(600)).count(), 600)
      << "OffsetOf is not 600 us at 3,600 us";
}

/// Test: Fourth interval, three intervals later.
/// Should be zero, but 16,666.67 us interval width messes up integer math.
TEST_F(DelayOffsetOf60HzTest, FourthInterval) {
  board.delayMicroseconds(start_time);
  delay.SetStart();

  // Advance time by three intervals, which is an exact us.
  auto new_time = start_time + Microseconds(50'000);

  // Check OffsetOf at start is 0 us
  EXPECT_EQ(delay.OffsetOf(new_time).count(), 0)
      << "OffsetOf is not zero at the start of the fourth interval";
}

/// Test: Seventh interval, six intervals later.
/// Should be zero, but 16,666.67 us interval width messes up integer math.
TEST_F(DelayOffsetOf60HzTest, SeventhInterval) {
  board.delayMicroseconds(start_time);
  delay.SetStart();

  // Advance time by six intervals, which is an exact us.
  auto new_time = start_time + Microseconds(100'000);

  // Check OffsetOf at start is 0 us
  EXPECT_EQ(delay.OffsetOf(new_time).count(), 0)
      << "OffsetOf is not zero at the start of the seventh interval";
}
