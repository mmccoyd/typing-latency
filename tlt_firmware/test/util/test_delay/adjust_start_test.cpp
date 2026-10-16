// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "data_types.h"
#include "delay_fixture.h"

using typing_latency_tester::Delay100HzFixture;
using typing_latency_tester::impl::Microseconds;

/// Extends Delay100HzFixture with a known start_time used by every test
class DelayAdjustStart100HzTest : public Delay100HzFixture {
 protected:
  const Microseconds start_time{3'000};
  const double tolerance_us{1e-6};
};

/// Test: ResidualOf is signed, folding the upper half of the frame negative
TEST_F(DelayAdjustStart100HzTest, ResidualOfIsSigned) {
  board.delayMicroseconds(start_time);
  delay.SetStart();

  // On the lattice, this frame and a later one
  EXPECT_NEAR(delay.ResidualOf(Microseconds(3'000)), 0.0, tolerance_us)
      << "ResidualOf is not zero at the refresh start";
  EXPECT_NEAR(delay.ResidualOf(Microseconds(23'000)), 0.0, tolerance_us)
      << "ResidualOf is not zero two frames after the refresh start";

  // Early in the frame reads positive, late in the frame reads negative
  EXPECT_NEAR(delay.ResidualOf(Microseconds(3'600)), 600.0, tolerance_us)
      << "ResidualOf is not +600 us at 600 us past the start";
  EXPECT_NEAR(delay.ResidualOf(Microseconds(12'600)), -400.0, tolerance_us)
      << "ResidualOf is not -400 us at 400 us before the next start";
}

/// Test: AdjustStart moves the start forward, and the offsets follow
TEST_F(DelayAdjustStart100HzTest, AdjustForward) {
  board.delayMicroseconds(start_time);
  delay.SetStart();

  delay.AdjustStart(400.0);

  EXPECT_EQ(delay.GetStartTime().count(), 3'400u)
      << "start did not move forward by 400 us";
  EXPECT_EQ(delay.OffsetOf(Microseconds(3'400)).count(), 0u)
      << "OffsetOf is not zero at the moved start";
  EXPECT_EQ(delay.OffsetOf(Microseconds(13'600)).count(), 200u)
      << "OffsetOf is not 200 us one frame and 200 us past the moved start";
}

/// Test: AdjustStart moves the start backward on a negative amount
TEST_F(DelayAdjustStart100HzTest, AdjustBackward) {
  board.delayMicroseconds(start_time);
  delay.SetStart();

  delay.AdjustStart(-400.0);

  EXPECT_EQ(delay.GetStartTime().count(), 2'600u)
      << "start did not move back by 400 us";
  EXPECT_EQ(delay.OffsetOf(Microseconds(3'600)).count(), 1'000u)
      << "OffsetOf is not 1,000 us at 1,000 us past the moved start";
}

/// Test: AdjustStart rounds a fractional amount to a whole microsecond
TEST_F(DelayAdjustStart100HzTest, AdjustRounds) {
  board.delayMicroseconds(start_time);
  delay.SetStart();

  delay.AdjustStart(0.4);
  EXPECT_EQ(delay.GetStartTime().count(), 3'000u)
      << "0.4 us did not round to no move";

  delay.AdjustStart(-0.6);
  EXPECT_EQ(delay.GetStartTime().count(), 2'999u)
      << "-0.6 us did not round to one microsecond back";
}

/// Test: Adjusting by a crossing's residual puts that crossing on the lattice
TEST_F(DelayAdjustStart100HzTest, AdjustByResidualLandsOnLattice) {
  board.delayMicroseconds(start_time);
  delay.SetStart();

  // A crossing 900 us into the frame, which the tracker reads as the lattice
  // sitting 900 us later than the start claims
  const Microseconds crossing{3'900};
  delay.AdjustStart(delay.ResidualOf(crossing));

  // That crossing, and the same phase frames later, now read as on-lattice
  EXPECT_NEAR(delay.ResidualOf(crossing), 0.0, tolerance_us)
      << "the crossing is not on the lattice after adjusting by its residual";
  EXPECT_NEAR(delay.ResidualOf(crossing + Microseconds(50'000)), 0.0,
              tolerance_us)
      << "the same phase five frames later is not on the lattice";
}
