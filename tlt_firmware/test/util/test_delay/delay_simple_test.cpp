// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "data_types.h"
#include "delay_fixture.h"

using typing_latency_tester::Delay100HzFixture;
using typing_latency_tester::impl::Microseconds;

/// Test: Delay to the first interval, a no-op
TEST_F(Delay100HzFixture, SimpleFirst) {
  // Set start 3,000
  board.delayMicroseconds(Microseconds(3'000));
  delay.SetStart();
  EXPECT_EQ(delay.GetStartTime().count(), 3'000u)
      << "SetStart did not set the start time to the current time";

  // Test delay(0, 0) target is 0, final is 3,000
  auto target = delay.DelayUntil(0, 0);
  EXPECT_EQ(target.count(), 0u) << "DelayUntil target is not zero";

  // Expect 0, 0 to be one refresh interval after start.
  // As checking where we should be takes some time.
  auto now = board.micros();
  EXPECT_EQ(now.count(), 13'000u)
      << "DelayUntil did not get us to the first interval time";
}

/// Test: Delay directly to the second interval.
TEST_F(Delay100HzFixture, SimpleSecond) {
  // Start at 3,000
  board.delayMicroseconds(Microseconds(3'000));
  delay.SetStart();
  EXPECT_EQ(delay.GetStartTime().count(), 3'000u)
      << "SetStart did not set the start time to the current time";

  // Move to 3,400, within first sub interval
  board.delayMicroseconds(Microseconds(400));

  // Check delay(0, 1) target is 1000, final is 4000
  auto target = delay.DelayUntil(0, 1);
  EXPECT_EQ(target.count(), 1'000u) << "DelayUntil target is not 1000";

  EXPECT_EQ(board.micros().count(), 4'000u)
      << "DelayUntil did not get us to the second interval time";
}
