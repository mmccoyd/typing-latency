// Shared GoogleTest fixture for refresh_delay tests
//
// Wires a BoardFake, a RefreshLattice at one monitor refresh rate, and the
// RefreshDelay that schedules onto it. Tests set the lattice start from the
// fake clock, then exercise the delay.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_TEST_UTIL_TEST_DELAY_DELAY_FIXTURE_H_
#define TLT_FIRMWARE_TEST_UTIL_TEST_DELAY_DELAY_FIXTURE_H_

#include <gtest/gtest.h>

#include <cstddef>

#include "board/board.h"
#include "util/refresh_delay.h"
#include "util/refresh_lattice.h"

namespace typing_latency_tester {

// Counts shared by every refresh_delay fixture below
inline constexpr std::size_t kDelayFixturePasses = 4;
inline constexpr std::size_t kDelayFixtureSubIntervals = 10;

/// 100 Hz: 10,000 us interval, 1,000 us sub interval, 250 us pass offset.
class Delay100HzFixture : public ::testing::Test {
 protected:
  // Captured as members so tests can read them by name in messages
  const impl::MicrosecondsF in_refresh_interval{1'000'000.0 / 100};
  const std::size_t in_passes = kDelayFixturePasses;
  const std::size_t in_sub_intervals = kDelayFixtureSubIntervals;

  BoardFake board{5};
  RefreshLattice lattice{in_refresh_interval};
  RefreshDelay delay{board, lattice, in_passes, in_sub_intervals};
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_TEST_UTIL_TEST_DELAY_DELAY_FIXTURE_H_
