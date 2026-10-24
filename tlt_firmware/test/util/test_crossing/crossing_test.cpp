// Test CrossingTracker over the fake stream: a known crossing placed
// between its straddling pair, a dip resetting the wait, and the edges
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "util/crossing.h"

#include <gtest/gtest.h>

#include <cstdint>

#include "board/board.h"
#include "board/synthetic_sensor.h"
#include "data_types.h"
#include "util/ms_window.h"
#include "util/util.h"

using typing_latency_tester::BoardFake;
using typing_latency_tester::Brightness;
using typing_latency_tester::CrossingTracker;
using typing_latency_tester::Direction;
using typing_latency_tester::kSubSamplesToSatisfy;
using typing_latency_tester::ReduceMs;
using typing_latency_tester::SubSampleFromCodes;
using typing_latency_tester::SyntheticSensor;
using typing_latency_tester::impl::Microseconds;

namespace {

/// The reference every run here is timed from: a press stamp well into
/// the stream
constexpr Microseconds kReference{10'000};

/// Feed the tracker ms by ms from the fake stream until it finds the
/// crossing or `max_ms` have gone by, as the sampler will; the goal is
/// given in codes and scaled to the sub-samples' unit as `Baseline` would
CrossingTracker Track(BoardFake& board, Brightness goal, Direction direction,
                      uint32_t max_ms) {
  CrossingTracker tracker(SubSampleFromCodes(goal), direction);
  for (uint32_t n = 0; n < max_ms; ++n) {
    const auto window = ReduceMs(board, kReference, n);
    EXPECT_TRUE(window.has_value()) << "ms " << n;
    if (!window || tracker.Feed(n, window->sub_samples)) {
      break;
    }
  }
  return tracker;
}

/// A rise from 400 to 2000 stepping 7,230 µs after the reference
SyntheticSensor RisingStep() {
  SyntheticSensor sensor;
  sensor.before = 400;
  sensor.after = 2000;
  sensor.step_at = kReference + Microseconds(7'230);
  return sensor;
}

}  // namespace

/// Test: The wait is today's 10 ms, as sub-samples
TEST(CrossingTracker, WaitIsTenMsOfSubSamples) {
  EXPECT_EQ(kSubSamplesToSatisfy, 200u);
}

/// Test: A step is placed between the straddling pair of sub-samples
TEST(CrossingTracker, StepIsPlacedBetweenTheStraddlingPair) {
  BoardFake board{2};
  board.SetReadSource(RisingStep());

  const auto tracker = Track(board, Brightness{1200}, Direction::kIncrease, 60);

  ASSERT_TRUE(tracker.Found());
  // The step at 7,230 lands 10 of sub-sample 14's 25 reads past it, so
  // its trimmed mean, 5 × 400 + 10 × 2000 over 15, is still short of the
  // goal; the run starts at 15, centered 7,275
  EXPECT_EQ(tracker.RunStartUs(), 7'275);
  // A quarter of the way up from 14's blend to 15's level, between their
  // centers 7,225 and 7,275, so 12.5 µs in, floored: nearer the step than
  // the midpoint a median's snap would give
  ASSERT_TRUE(tracker.CrossUs().has_value());
  EXPECT_EQ(*tracker.CrossUs(), 7'237);
}

/// Test: A fall places the same way
TEST(CrossingTracker, FallIsPlacedTheSameWay) {
  BoardFake board{2};
  auto sensor = RisingStep();
  sensor.before = 2000;
  sensor.after = 400;
  board.SetReadSource(sensor);

  const auto tracker = Track(board, Brightness{1200}, Direction::kDecrease, 60);

  ASSERT_TRUE(tracker.Found());
  EXPECT_EQ(tracker.RunStartUs(), 7'275);
  EXPECT_EQ(*tracker.CrossUs(), 7'237);
}

/// Test: A dip below the goal inside the wait resets it, and the run
/// restarts after the dip with a new straddling pair
TEST(CrossingTracker, DipBelowTheGoalResetsTheWait) {
  BoardFake board{2};
  const auto sensor = RisingStep();
  // One trough from 12,000 to 12,500 µs after the reference, to 1000
  board.SetReadSource([sensor](Microseconds at) {
    const uint16_t read = sensor(at);
    const auto since = at - kReference;
    if (since >= Microseconds(12'000) && since < Microseconds(12'500)) {
      return static_cast<uint16_t>(read - 1000);
    }
    return read;
  });

  const auto tracker = Track(board, Brightness{1200}, Direction::kIncrease, 60);

  ASSERT_TRUE(tracker.Found());
  // The first clean sub-sample is ms 13's first, centered 12,525; its
  // prior, centered 12,475, is in the trough at 1000
  EXPECT_EQ(tracker.RunStartUs(), 12'525);
  EXPECT_EQ(*tracker.CrossUs(), 12'485);
}

/// Test: A dip that stays at or past the goal doesn't reset the wait
TEST(CrossingTracker, DipAboveTheGoalKeepsTheWait) {
  BoardFake board{2};
  auto sensor = RisingStep();
  sensor.pwm_period = Microseconds(5'560);
  sensor.pwm_low = Microseconds(500);
  sensor.pwm_depth = 500;  // troughs at 1500, past the goal of 1200
  board.SetReadSource(sensor);

  const auto tracker = Track(board, Brightness{1200}, Direction::kIncrease, 60);

  ASSERT_TRUE(tracker.Found());
  EXPECT_EQ(tracker.RunStartUs(), 7'275);
}

/// Test: PWM troughs below the goal every period never let the wait
/// complete, as today's rule on 1 ms samples wouldn't either
TEST(CrossingTracker, TroughsBelowTheGoalEveryPeriodNeverConfirm) {
  BoardFake board{2};
  auto sensor = RisingStep();
  sensor.pwm_period = Microseconds(5'560);
  sensor.pwm_low = Microseconds(500);
  sensor.pwm_depth = 1000;  // troughs at 1000, short of the goal
  board.SetReadSource(sensor);

  const auto tracker = Track(board, Brightness{1200}, Direction::kIncrease, 60);

  EXPECT_FALSE(tracker.Found());
}

/// Test: Never reaching the goal is no crossing
TEST(CrossingTracker, NoCrossingIsNotFound) {
  BoardFake board{2};
  SyntheticSensor sensor;
  sensor.before = 400;
  sensor.step_at = Microseconds(1'000'000);
  board.SetReadSource(sensor);

  const auto tracker = Track(board, Brightness{1200}, Direction::kIncrease, 60);

  EXPECT_FALSE(tracker.Found());
}

/// Test: A run from the first sub-sample fed has a start but no pair
TEST(CrossingTracker, AlreadyPastTheGoalHasNoPair) {
  BoardFake board{2};
  SyntheticSensor sensor;
  sensor.before = 2000;
  sensor.step_at = Microseconds(1'000'000);
  board.SetReadSource(sensor);

  const auto tracker = Track(board, Brightness{1200}, Direction::kIncrease, 60);

  ASSERT_TRUE(tracker.Found());
  EXPECT_EQ(tracker.RunStartUs(), -475);
  EXPECT_FALSE(tracker.CrossUs().has_value());
}
