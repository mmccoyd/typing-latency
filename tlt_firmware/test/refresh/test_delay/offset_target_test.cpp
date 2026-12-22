// Test RefreshDelay::OffsetTarget's subinterval and pass offsets.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "data_types.h"
#include "delay_fixture.h"

using typing_latency_tester::Delay100HzFixture;
using typing_latency_tester::impl::SpanUs;

/// Test: OffsetTarget returns expected subinterval and pass offsets.
TEST_F(Delay100HzFixture, OffsetTargetSimpleForward) {
  // Set a simple time and start
  board.delayMicroseconds(SpanUs{3'000});  // start don't affect test
  lattice.set_start(board.micros());

  // Check OffsetTarget at interval start is 0
  EXPECT_EQ(delay.OffsetTarget(0, 0).count(), 0u)
      << "OffsetTarget is not zero at the start of the interval";

  // Check OffsetTarget second subinterval is 1,000
  EXPECT_EQ(delay.OffsetTarget(0, 1).count(), 1'000u)
      << "OffsetTarget is not 1,000 μs at the second subinterval";

  // Check OffsetTarget at interval start is 0
  EXPECT_EQ(delay.OffsetTarget(1, 1).count(), 1'250u)
      << "OffsetTarget is not 1,250 μs at the pass 1 of sub int 1";
}
