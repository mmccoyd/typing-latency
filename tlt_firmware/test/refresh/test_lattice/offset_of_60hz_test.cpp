// Test RefreshLattice::OffsetOf on a 60 Hz lattice.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "data_types.h"
#include "lattice_fixture.h"

using typing_latency_tester::Lattice60HzFixture;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::MicrosecondsF;

/// Test: First interval.
TEST_F(Lattice60HzFixture, FirstInterval) {
  // Check OffsetOf at first interval start is 0
  EXPECT_EQ(lattice.OffsetOf(start_time).count(), 0u)
      << "OffsetOf is not zero at the start of the interval";

  // Check OffsetOf at 3,600 μs is 600 μs
  EXPECT_EQ(lattice.OffsetOf(start_time + Microseconds(600)).count(), 600u)
      << "OffsetOf is not 600 μs at 3,600 μs";
}

/// Test: Fourth interval, three intervals later.
///
/// Should be zero, but 16,666.67 μs refresh period messes up integer math.
TEST_F(Lattice60HzFixture, FourthInterval) {
  // Advance time by three intervals, which is an exact μs.
  auto new_time = start_time + Microseconds(50'000);

  // Check OffsetOf at start is 0 μs
  EXPECT_EQ(lattice.OffsetOf(new_time).count(), 0u)
      << "OffsetOf is not zero at the start of the fourth interval";
}

/// Test: A time on a lattice point can read a hair under the period.
///
/// The stored fractional period is itself a hair large.
/// `OffsetOf` calls that zero.
TEST_F(Lattice60HzFixture, OnLatticePointReadsHairUnderPeriod) {
  // Three periods on, which the stored period places a few femtoseconds short
  const auto on_point = start_time + Microseconds(50'000);
  const auto unrounded = lattice.OffsetOfMicroF(on_point);

  // The edge is real: the unrounded offset sits just below the period
  EXPECT_LT(unrounded, in_refresh_interval)
      << "unrounded offset is not below the period";
  EXPECT_GT(unrounded, in_refresh_interval - MicrosecondsF{1e-9})
      << "unrounded offset is not within a hair of the period";

  // The rounded offset wraps it to zero; the residual folds it negative
  EXPECT_EQ(lattice.OffsetOf(on_point).count(), 0u)
      << "OffsetOf did not treat a hair under the period as zero";
  EXPECT_NEAR(lattice.ResidualOf(on_point).count(), 0.0, 1e-9)
      << "ResidualOf is not about zero on the lattice point";
}

/// Test: Seventh interval, six intervals later.
///
/// Should be zero, but 16,666.67 μs refresh period messes up integer math.
TEST_F(Lattice60HzFixture, SeventhInterval) {
  // Advance time by six intervals, which is an exact μs.
  auto new_time = start_time + Microseconds(100'000);

  // Check OffsetOf at start is 0 μs
  EXPECT_EQ(lattice.OffsetOf(new_time).count(), 0u)
      << "OffsetOf is not zero at the start of the seventh interval";
}
