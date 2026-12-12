// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "data_types.h"
#include "lattice_fixture.h"

using typing_latency_tester::Lattice100HzFixture;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::MicrosecondsF;

/// Test: ResidualOf is signed, folding the upper half of the frame negative.
TEST_F(Lattice100HzFixture, ResidualOfIsSigned) {
  // On the lattice, this frame and a later one
  EXPECT_NEAR(lattice.ResidualOf(Microseconds(3'000)).count(), 0.0,
              tolerance_us)
      << "ResidualOf is not zero at the refresh start";
  EXPECT_NEAR(lattice.ResidualOf(Microseconds(23'000)).count(), 0.0,
              tolerance_us)
      << "ResidualOf is not zero two frames after the refresh start";

  // Early in the frame reads positive, late in the frame reads negative
  EXPECT_NEAR(lattice.ResidualOf(Microseconds(3'600)).count(), 600.0,
              tolerance_us)
      << "ResidualOf is not +600 us at 600 us past the start";
  EXPECT_NEAR(lattice.ResidualOf(Microseconds(12'600)).count(), -400.0,
              tolerance_us)
      << "ResidualOf is not -400 us at 400 us before the next start";
}

/// Test: AdjustStart moves the start forward, and the offsets follow.
TEST_F(Lattice100HzFixture, AdjustForward) {
  lattice.AdjustStart(MicrosecondsF{400.0});

  EXPECT_EQ(lattice.start_time().count(), 3'400u)
      << "start did not move forward by 400 us";
  EXPECT_EQ(lattice.OffsetOf(Microseconds(3'400)).count(), 0u)
      << "OffsetOf is not zero at the moved start";
  EXPECT_EQ(lattice.OffsetOf(Microseconds(13'600)).count(), 200u)
      << "OffsetOf is not 200 us one frame and 200 us past the moved start";
}

/// Test: AdjustStart moves the start backward on a negative amount.
TEST_F(Lattice100HzFixture, AdjustBackward) {
  lattice.AdjustStart(MicrosecondsF{-400.0});

  EXPECT_EQ(lattice.start_time().count(), 2'600u)
      << "start did not move back by 400 us";
  EXPECT_EQ(lattice.OffsetOf(Microseconds(3'600)).count(), 1'000u)
      << "OffsetOf is not 1,000 us at 1,000 us past the moved start";
}

/// Test: AdjustStart rounds a fractional amount to a whole microsecond.
TEST_F(Lattice100HzFixture, AdjustRounds) {
  lattice.AdjustStart(MicrosecondsF{0.4});
  EXPECT_EQ(lattice.start_time().count(), 3'000u)
      << "0.4 us did not round to no move";

  lattice.AdjustStart(MicrosecondsF{-0.6});
  EXPECT_EQ(lattice.start_time().count(), 2'999u)
      << "-0.6 us did not round to one microsecond back";
}

/// Test: Adjusting by a crossing's residual puts that crossing on the lattice.
TEST_F(Lattice100HzFixture, AdjustByResidualLandsOnLattice) {
  // A crossing 900 us into the frame, which the tracker reads as the lattice
  // sitting 900 us later than the start claims
  const Microseconds crossing{3'900};
  lattice.AdjustStart(lattice.ResidualOf(crossing));

  // That crossing, and the same phase frames later, now read as on-lattice
  EXPECT_NEAR(lattice.ResidualOf(crossing).count(), 0.0, tolerance_us)
      << "the crossing is not on the lattice after adjusting by its residual";
  EXPECT_NEAR(lattice.ResidualOf(crossing + Microseconds(50'000)).count(), 0.0,
              tolerance_us)
      << "the same phase five frames later is not on the lattice";
}
