// Test RefreshLattice::OffsetOf on a 100 Hz lattice, high uptime too.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "data_types.h"
#include "lattice_fixture.h"
#include "refresh/lattice.h"

using typing_latency_tester::Lattice100HzFixture;
using typing_latency_tester::RefreshLattice;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::MicrosecondsF;

/// Test: First interval.
TEST_F(Lattice100HzFixture, FirstInterval) {
  // Check OffsetOf at interval start is 0
  EXPECT_EQ(lattice.OffsetOf(start_time).count(), 0u)
      << "OffsetOf is not zero at the start of the interval";

  // Check OffsetOf at 3,600 μs is 600 μs
  EXPECT_EQ(lattice.OffsetOf(Microseconds(3'600)).count(), 600u)
      << "OffsetOf is not 600 μs at 3,600 μs";
}

/// Test: Second interval.
TEST_F(Lattice100HzFixture, SecondInterval) {
  // Check OffsetOf at 13,600 μs is 600 μs
  EXPECT_EQ(lattice.OffsetOf(Microseconds(13'600)).count(), 600u)
      << "OffsetOf is not 600 μs at 13,600 μs";
}

/// Test: Offsets at high uptime, above the 32-bit range.
TEST(LatticeOffsetOf100Hz, HighUptime) {
  // Start the lattice above the 32-bit range
  const Microseconds start{0x1'0000'0000ull + 3'000};
  RefreshLattice lattice{MicrosecondsF{10'000.0}};
  lattice.set_start(start);

  // Offset partway into the interval
  EXPECT_EQ(lattice.OffsetOf(start + Microseconds(300)).count(), 300u)
      << "OffsetOf is not 300 μs at start + 300 μs";

  // Offset further into the interval
  EXPECT_EQ(lattice.OffsetOf(start + Microseconds(3'600)).count(), 3'600u)
      << "OffsetOf is not 3,600 μs at start + 3,600 μs";
}

/// Test: Fourth interval, three intervals later.
///
/// Integer math still works with nice 10,000 μs refresh period.
TEST_F(Lattice100HzFixture, FourthInterval) {
  // Advance time by three intervals, which is an exact μs.
  auto new_time = start_time + Microseconds(30'000);

  // Check OffsetOf at start is 0 μs
  EXPECT_EQ(lattice.OffsetOf(new_time).count(), 0u)
      << "OffsetOf is not zero at the start of the fourth interval";
}

/// Test: Seventh interval, six intervals later.
TEST_F(Lattice100HzFixture, SeventhInterval) {
  // Advance time by six intervals, which is an exact μs.
  auto new_time = start_time + Microseconds(60'000);

  // Check OffsetOf at start is 0 μs
  EXPECT_EQ(lattice.OffsetOf(new_time).count(), 0u)
      << "OffsetOf is not zero at the start of the seventh interval";
}
