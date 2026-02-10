// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "util/delay.h"

#include <gtest/gtest.h>

#include <random>

#include "board/board.h"
#include "system/chrono.h"

using typing_latency_tester::BoardFake;
using typing_latency_tester::SyncDelay;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::Milliseconds;

TEST(Delay, CompilesAndRuns) {
  // Just ensure it compiles and runs. No test of actual delay.
  BoardFake board = BoardFake(5);
  SyncDelay delay = SyncDelay(board, 60, 10);
  delay.DelayUntil(0);
  delay.DelayUntil(1);
}

/// Time delta between two time stamps, modulo the monitor interval,
/// as float count of sub intervals
float TimeDeltaModFloat(Microseconds start, Microseconds end,
                        Microseconds refresh_interval_us,
                        Microseconds sub_interval_us) {
  Microseconds delta = (end - start) % refresh_interval_us;
  return static_cast<float>(delta.count()) / sub_interval_us.count();
}

TEST(Delay, DelayThroughWrap) {
  // Test that delay works even when micros() wraps around.
  BoardFake board = BoardFake(5);

  // Interval 10ms, sub interval 1000us
  const auto monitor_refresh_hz = 100u;
  const auto sub_intervals = 10u;
  const auto refresh_interval_us = Microseconds(1000000 / monitor_refresh_hz);
  const auto sub_interval_width_us =
      Microseconds(1000000 / (monitor_refresh_hz * sub_intervals));

  const auto start_delay = Microseconds(0xFFFFFFFFull - 200 + 1);
  const auto expected_end_micros = Microseconds(800);

  SyncDelay delay = SyncDelay(board, monitor_refresh_hz, sub_intervals);

  // Move clock just before wrap to zero
  board.delayMicroseconds(start_delay);

  // Initialize Delay with first AB transition, check that
  delay.DelayUntil(0);
  Microseconds reference_micros = board.micros();
  EXPECT_EQ(reference_micros.count(), start_delay.count());

  // Delay until the next sub interval, which will wrap, check
  delay.DelayUntil(1);
  Microseconds end_micros = board.micros();
  EXPECT_EQ(end_micros.count(), expected_end_micros.count())
      << "DelayUntil did not get us to the expected time after wrap";

  auto fractional_sub_interval = TimeDeltaModFloat(
      reference_micros, end_micros, refresh_interval_us, sub_interval_width_us);
  EXPECT_NEAR(fractional_sub_interval, 1.0f, 0.1f)
      << "DelayUntil did not get us to the expected sub interval after wrap";
}

TEST(Delay, DelayMatchesSubInterval) {
  // Test through 32-bit wrap and random delays
  // Parameters
  const auto monitor_refresh_hz = 60u;
  const unsigned int sub_intervals = 50u;

  const Microseconds refresh_interval_us =
      Microseconds(1000000 / monitor_refresh_hz);
  const Microseconds sub_interval_us = refresh_interval_us / sub_intervals;

  // Random delay between transition starts
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<> dis(50, 80);

  BoardFake board = BoardFake(5);
  auto start_delay = Microseconds(0xFFFFFFFFull - 200);
  board.delayMicroseconds(Microseconds(start_delay));
  SyncDelay delay = SyncDelay(board, monitor_refresh_hz, sub_intervals);

  // Initialize Delay with first transition
  delay.DelayUntil(0);
  Microseconds reference_micros = board.micros();

  // Test following transitions
  for (auto sub_interval = 1u; sub_interval < sub_intervals; ++sub_interval) {
    // Random delay till the next AB transition start
    board.delay(Milliseconds(dis(gen)));
    delay.DelayUntil(sub_interval);
    Microseconds end_micros = board.micros();
    auto fractional_sub_interval = TimeDeltaModFloat(
        reference_micros, end_micros, refresh_interval_us, sub_interval_us);
    EXPECT_NEAR(fractional_sub_interval, static_cast<float>(sub_interval), 0.1f)
        << "DelayUntil " << sub_interval
        << " did not get us to the expected sub interval";
  }
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);

  if (RUN_ALL_TESTS())
    ;

  return 0;
}
