// Test CrossingTracker over the fake stream.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// Covers a known crossing placed between its straddling pair,
// a dip resetting the wait, and the edges.

#include "sample/crossing_tracker.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <tuple>

#include "benchmark/synthetic_sensor.h"
#include "board/board.h"
#include "config.h"
#include "data_types.h"
#include "sample/ms_window.h"
#include "sample/util.h"

using typing_latency_tester::BoardFake;
using typing_latency_tester::CleanedBright;
using typing_latency_tester::CrossingTracker;
using typing_latency_tester::Direction;
using typing_latency_tester::kBGoalHold;
using typing_latency_tester::kSubSamplesPerMs;
using typing_latency_tester::RawBright;
using typing_latency_tester::ReduceMs;
using typing_latency_tester::SubSampleFromCodes;
using typing_latency_tester::SyntheticSensor;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::OffsetUs;

namespace {

/// The press stamp, well into the stream, that every run here is timed from.
constexpr Microseconds kReference{10'000};

/// Feeds the tracker ms by ms from the fake stream, as the sampler will.
///
/// Stops when the tracker finds the crossing or `max_ms` have gone by.
/// The goal is given in codes,
/// and scaled to the subsamples' unit as `Baseline` would.
CrossingTracker Track(BoardFake& board, RawBright goal, Direction direction,
                      uint32_t max_ms) {
  CrossingTracker tracker(SubSampleFromCodes(goal), direction);
  for (uint32_t n = 0; n < max_ms; ++n) {
    const auto window = ReduceMs(board, kReference, n);
    EXPECT_TRUE(window.has_value()) << "ms " << n;
    if (!window || tracker.AddMs(n, window->sub_samples)) {
      break;
    }
  }
  return tracker;
}

/// A tracker that also says which window its confirmed run began in.
///
/// The firmware has no use for that.
class RunStartTracker : public CrossingTracker {
 public:
  using CrossingTracker::CrossingTracker;

  /// Index of the window holding the confirmed run's first subsample.
  [[nodiscard]] uint32_t RunStartIdx() const { return run_start_idx_; }
};

/// The B goal hold in whole ms, the unit `Add` steps in.
constexpr uint32_t kHoldMs = kBGoalHold.count();

/// Goal, and levels past and short of it, for the subsample array tests.
constexpr CleanedBright kGoal{15'000};
constexpr CleanedBright kPast{30'000};
constexpr CleanedBright kShort{6'000};

/// Returns one ms of subsamples, all at `level`.
std::array<CleanedBright, kSubSamplesPerMs> Fill(CleanedBright level) {
  std::array<CleanedBright, kSubSamplesPerMs> sub_samples{};
  sub_samples.fill(level);
  return sub_samples;
}

/// Returns a rise from 400 to 2000 stepping 7,230 μs after the reference.
SyntheticSensor RisingStep() {
  SyntheticSensor sensor;
  sensor.before = 400;
  sensor.after = 2000;
  sensor.step_at = kReference + Microseconds(7'230);
  return sensor;
}

}  // namespace

// The wait's edges, fed as subsample arrays rather than the fake stream,
// so each run's length is exact

/// Test: A run from the first subsample confirms on the wait's last one.
///
/// That's the last subsample of the wait's final ms, and not a ms sooner.
TEST(CrossingTracker, ConfirmsOnTheWaitsLastSubSample) {
  RunStartTracker tracker(kGoal, Direction::kIncrease);

  // Every ms before the wait's last leaves it unconfirmed
  for (uint32_t n = 0; n + 1 < kHoldMs; ++n) {
    EXPECT_FALSE(tracker.AddMs(n, Fill(kPast))) << "ms " << n;
  }
  EXPECT_TRUE(tracker.AddMs(kHoldMs - 1, Fill(kPast)));
  EXPECT_EQ(tracker.RunStartIdx(), 0u);
}

/// Test: A run one subsample short of the wait doesn't confirm.
///
/// A short run follows it, and the next run must wait in full again.
TEST(CrossingTracker, OneSubSampleShortOfTheWaitDoesNotConfirm) {
  RunStartTracker tracker(kGoal, Direction::kIncrease);

  // Past for the wait's ms, but the final subsample is short: a run of
  // `kBGoalHoldSubSamples - 1`
  const uint32_t last = kHoldMs - 1;
  for (uint32_t n = 0; n < last; ++n) {
    EXPECT_FALSE(tracker.AddMs(n, Fill(kPast))) << "ms " << n;
  }
  auto ends_short = Fill(kPast);
  ends_short.back() = kShort;
  EXPECT_FALSE(tracker.AddMs(last, ends_short));

  // The run restarting at the next ms confirms a full wait later
  const uint32_t restart = last + 1;
  for (uint32_t n = restart; n < restart + last; ++n) {
    EXPECT_FALSE(tracker.AddMs(n, Fill(kPast))) << "ms " << n;
  }
  EXPECT_TRUE(tracker.AddMs(restart + last, Fill(kPast)));
  EXPECT_EQ(tracker.RunStartIdx(), restart);
}

/// Test: The wait counts subsamples, not ms.
///
/// A run starting mid-ms confirms partway into the ms after the wait's span.
TEST(CrossingTracker, WaitCountsSubSamplesAcrossMs) {
  RunStartTracker tracker(kGoal, Direction::kIncrease);

  // The run starts at subsample 5 of ms 0
  constexpr size_t kStart = 5;
  auto rises = Fill(kPast);
  std::fill(rises.begin(), rises.begin() + kStart, kShort);
  EXPECT_FALSE(tracker.AddMs(0, rises));

  // The wait's ms all pass short of the full run; the next one confirms
  for (uint32_t n = 1; n < kHoldMs; ++n) {
    EXPECT_FALSE(tracker.AddMs(n, Fill(kPast))) << "ms " << n;
  }
  EXPECT_TRUE(tracker.AddMs(kHoldMs, Fill(kPast)));
  EXPECT_EQ(tracker.RunStartIdx(), 0u);
}

/// Test: A short ms after the confirmation changes nothing.
TEST(CrossingTracker, ShortAfterConfirmingChangesNothing) {
  RunStartTracker tracker(kGoal, Direction::kIncrease);
  for (uint32_t n = 0; n < kHoldMs; ++n) {
    std::ignore = tracker.AddMs(n, Fill(kPast));
  }
  ASSERT_TRUE(tracker.found());

  EXPECT_TRUE(tracker.AddMs(kHoldMs, Fill(kShort)));
  EXPECT_EQ(tracker.RunStartIdx(), 0u);
}

/// Test: A step is placed between the straddling pair of subsamples.
TEST(CrossingTracker, StepIsPlacedBetweenTheStraddlingPair) {
  BoardFake board{2};
  board.set_read_source(RisingStep());

  const auto tracker = Track(board, RawBright{1200}, Direction::kIncrease, 60);

  ASSERT_TRUE(tracker.found());
  // The step at 7,230 lands 10 of subsample 14's 25 reads past it, so
  // its trimmed mean, 5 × 400 + 10 × 2000 over 15, is still short of the
  // goal; the run starts at 15, centered 7,275
  // A quarter of the way up from 14's blend to 15's level, between their
  // centers 7,225 and 7,275, so 12.5 μs in, floored: nearer the step than
  // the midpoint a median's snap would give
  ASSERT_TRUE(tracker.CrossUs().has_value());
  EXPECT_EQ(*tracker.CrossUs(), OffsetUs{7'237});
}

/// Test: A fall places the same way.
TEST(CrossingTracker, FallIsPlacedTheSameWay) {
  BoardFake board{2};
  auto sensor = RisingStep();
  sensor.before = 2000;
  sensor.after = 400;
  board.set_read_source(sensor);

  const auto tracker = Track(board, RawBright{1200}, Direction::kDecrease, 60);

  ASSERT_TRUE(tracker.found());
  EXPECT_EQ(*tracker.CrossUs(), OffsetUs{7'237});
}

/// Test: A dip below the goal inside the wait resets it.
///
/// The run restarts after the dip with a new straddling pair.
TEST(CrossingTracker, DipBelowTheGoalResetsTheWait) {
  BoardFake board{2};
  const auto sensor = RisingStep();
  // One trough from 12,000 to 12,500 μs after the reference, to 1000
  board.set_read_source([sensor](Microseconds at) {
    const uint16_t read = sensor(at);
    const auto since = at - kReference;
    if (since >= Microseconds(12'000) && since < Microseconds(12'500)) {
      return static_cast<uint16_t>(read - 1000);
    }
    return read;
  });

  const auto tracker = Track(board, RawBright{1200}, Direction::kIncrease, 60);

  ASSERT_TRUE(tracker.found());
  // The first clean subsample is ms 13's first, centered 12,525; its
  // prior, centered 12,475, is in the trough at 1000
  EXPECT_EQ(*tracker.CrossUs(), OffsetUs{12'485});
}

/// Test: A dip that stays at or past the goal doesn't reset the wait.
TEST(CrossingTracker, DipAboveTheGoalKeepsTheWait) {
  BoardFake board{2};
  auto sensor = RisingStep();
  sensor.pwm_period = Microseconds(5'560);
  sensor.pwm_low = Microseconds(500);
  sensor.pwm_depth = 500;  // troughs at 1500, past the goal of 1200
  board.set_read_source(sensor);

  const auto tracker = Track(board, RawBright{1200}, Direction::kIncrease, 60);

  ASSERT_TRUE(tracker.found());
  // The same crossing as the step without troughs: the run held from 15
  EXPECT_EQ(tracker.CrossUs(), OffsetUs{7'237});
}

/// Test: PWM troughs below the goal every period never let the wait complete.
TEST(CrossingTracker, TroughsBelowTheGoalEveryPeriodNeverConfirm) {
  BoardFake board{2};
  auto sensor = RisingStep();
  sensor.pwm_period = Microseconds(5'560);
  sensor.pwm_low = Microseconds(500);
  sensor.pwm_depth = 1000;  // troughs at 1000, short of the goal
  board.set_read_source(sensor);

  const auto tracker = Track(board, RawBright{1200}, Direction::kIncrease, 60);

  EXPECT_FALSE(tracker.found());
}

/// Test: Never reaching the goal is no crossing.
TEST(CrossingTracker, NoCrossingIsNotFound) {
  BoardFake board{2};
  SyntheticSensor sensor;
  sensor.before = 400;
  sensor.step_at = Microseconds(1'000'000);
  board.set_read_source(sensor);

  const auto tracker = Track(board, RawBright{1200}, Direction::kIncrease, 60);

  EXPECT_FALSE(tracker.found());
}

/// Test: A run from the first subsample fed has no pair to cross between.
TEST(CrossingTracker, AlreadyPastTheGoalHasNoPair) {
  BoardFake board{2};
  SyntheticSensor sensor;
  sensor.before = 2000;
  sensor.step_at = Microseconds(1'000'000);
  board.set_read_source(sensor);

  const auto tracker = Track(board, RawBright{1200}, Direction::kIncrease, 60);

  ASSERT_TRUE(tracker.found());
  EXPECT_FALSE(tracker.CrossUs().has_value());
}
