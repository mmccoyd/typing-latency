// Shared GoogleTest fixtures for RefreshLattice tests.
//
// Each fixture holds a RefreshLattice at one monitor refresh rate, with its
// start already set to a known time. No board: the lattice is pure math on
// time stamps.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_TEST_REFRESH_TEST_LATTICE_LATTICE_FIXTURE_H_
#define TLT_FIRMWARE_TEST_REFRESH_TEST_LATTICE_LATTICE_FIXTURE_H_

#include <gtest/gtest.h>

#include "data_types.h"
#include "refresh/lattice.h"

namespace typing_latency_tester {

/// 100 Hz: 10,000 μs interval, started at 3,000 μs.
class Lattice100HzFixture : public ::testing::Test {
 protected:
  const impl::MicrosecondsF in_refresh_interval{1'000'000.0 / 100};
  const impl::Microseconds start_time{3'000};
  const double tolerance_us{1e-6};

  RefreshLattice lattice{in_refresh_interval};

  void SetUp() override { lattice.set_start(start_time); }
};

/// 60 Hz: 16,666.67 μs interval, started at 3,000 μs.
class Lattice60HzFixture : public ::testing::Test {
 protected:
  const impl::MicrosecondsF in_refresh_interval{1'000'000.0 / 60};
  const impl::Microseconds start_time{3'000};

  RefreshLattice lattice{in_refresh_interval};

  void SetUp() override { lattice.set_start(start_time); }
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_TEST_REFRESH_TEST_LATTICE_LATTICE_FIXTURE_H_
