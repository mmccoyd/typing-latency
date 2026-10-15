// Shared GoogleTest fixtures for refresh_delay tests
//
// Each fixture wires a BoardFake plus a RefreshDelay configured for one
// monitor refresh rate (the values that vary across files in this suite).
// Tests that need extra members (a known start_time, for example) extend
// the fixture rather than redefining the whole setup.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_TEST_UTIL_TEST_DELAY_DELAY_FIXTURE_H_
#define TLT_FIRMWARE_TEST_UTIL_TEST_DELAY_DELAY_FIXTURE_H_

#include <cstddef>

#include <gtest/gtest.h>

#include "board/board.h"
#include "util/refresh_delay.h"

namespace typing_latency_tester {

// Counts shared by every refresh_delay fixture below
inline constexpr std::size_t kDelayFixturePasses = 4;
inline constexpr std::size_t kDelayFixtureSubIntervals = 10;

/// 100 Hz: 10,000 us interval, 1,000 us sub interval, 250 us pass offset.
class Delay100HzFixture : public ::testing::Test {
 protected:
  // Captured as members so tests can read them by name in messages
  const double in_refresh_interval_us = 1'000'000.0 / 100;
  const std::size_t in_passes = kDelayFixturePasses;
  const std::size_t in_sub_intervals = kDelayFixtureSubIntervals;

  BoardFake board{5};
  RefreshDelay delay{board, in_refresh_interval_us, in_passes,
                     in_sub_intervals};
};

/// 60 Hz: 16,666.67 us interval, 1,666.67 us sub interval, 416.67 us pass.
class Delay60HzFixture : public ::testing::Test {
 protected:
  const double in_refresh_interval_us = 1'000'000.0 / 60;
  const std::size_t in_passes = kDelayFixturePasses;
  const std::size_t in_sub_intervals = kDelayFixtureSubIntervals;

  BoardFake board{5};
  RefreshDelay delay{board, in_refresh_interval_us, in_passes,
                     in_sub_intervals};
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_TEST_UTIL_TEST_DELAY_DELAY_FIXTURE_H_
