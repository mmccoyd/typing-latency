// Tests that RefreshDelay's targets follow the lattice's period
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include <tuple>

#include "data_types.h"
#include "delay_fixture.h"

namespace typing_latency_tester {

/// Test: a period the lattice adopts mid run moves the targets with it.
TEST_F(Delay100HzFixture, TargetsFollowAnAdoptedPeriod) {
  EXPECT_EQ(delay.OffsetTarget(0, 1).count(), 1'000u);

  // 0.1% wide of 10,000 us, so 1,001 us sub intervals and 250.25 us offsets
  ASSERT_TRUE(
      lattice.Adopt(impl::MicrosecondsF{10'010.0}, impl::Microseconds{3'000}));

  EXPECT_EQ(delay.OffsetTarget(0, 1).count(), 1'001u);
  EXPECT_EQ(delay.OffsetTarget(2, 3).count(), 3'504u);
}

/// Test: the delay lands on the adopted lattice, from its new start.
TEST_F(Delay100HzFixture, DelayLandsOnTheAdoptedLattice) {
  ASSERT_TRUE(lattice.Adopt(impl::MicrosecondsF{10'010.0}, board.micros()));

  std::ignore = delay.DelayUntil(0, 1);

  EXPECT_NEAR(lattice.OffsetOfMicroF(board.micros()).count(), 1'001.0, 5.0);
}

}  // namespace typing_latency_tester
