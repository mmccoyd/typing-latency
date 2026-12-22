// Test boundary semantics of SampleArray(..., brightness_tgt, ...).
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "_shared/board_fake_scripted.h"
#include "config.h"
#include "data_types.h"
#include "sample/ms_window.h"
#include "sample/sample_array.h"
#include "sample/util.h"

using typing_latency_tester::BoardFakeScripted;
using typing_latency_tester::Direction;
using typing_latency_tester::kBGoalHold;
using typing_latency_tester::kSamplingTailAfterHold;
using typing_latency_tester::RawBright;
using typing_latency_tester::SampleArrayLarge;
using typing_latency_tester::SubSampleFromCodes;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::Milliseconds;

namespace {
/// The press stamp, well into the stream, that every array here is timed from.
constexpr Microseconds kReference{10'000};
}  // namespace

/// Test: Hitting and never passing target is sufficient. Increasing.
TEST(RisingStepEqual, IncreaseTreatsExactTargetAsSatisfied) {
  // Rising step that lands exactly on the target. Equality case for kIncrease
  // (short of the goal is strict <, so equal must count as satisfied)
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(400)},                   // below: ms 0..2
      {kReference + Microseconds(2'500), RawBright(600)},  // at tgt: ms 3..
  });
  board.AdvanceClock(kReference);

  // Target 600, rising direction; post-step brightness equals tgt exactly
  auto arr = SampleArrayLarge();
  arr.Fill(board, kReference, SubSampleFromCodes(RawBright(600)),
           Direction::kIncrease);

  // Latch at sample 3 — equal-to-target counts
  EXPECT_TRUE(arr.latency().idx.has_value());
  EXPECT_EQ(arr.latency().idx, 3u);
  EXPECT_EQ(arr.latency().span, Milliseconds(3));

  // 3 pre-latch + the hold, latch ms included, + the tail
  EXPECT_EQ(arr.samples_cnt_,
            3u + kBGoalHold.count() + kSamplingTailAfterHold.count());
}

/// Test: Hitting and never passing target is sufficient. Decreasing.
TEST(FallingStepEqual, DecreaseTreatsExactTargetAsSatisfied) {
  // Falling step that lands exactly on the target. Equality case for kDecrease
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(900)},                   // above: ms 0, 1
      {kReference + Microseconds(1'500), RawBright(700)},  // at tgt: ms 2..
  });
  board.AdvanceClock(kReference);

  // Target 700, falling direction; short of the goal is tgt < brightness,
  // so equal counts
  auto arr = SampleArrayLarge();
  arr.Fill(board, kReference, SubSampleFromCodes(RawBright(700)),
           Direction::kDecrease);

  // Latch at sample 2 — equal-to-target satisfies on the falling side too
  EXPECT_TRUE(arr.latency().idx.has_value());
  EXPECT_EQ(arr.latency().idx, 2u);
  EXPECT_EQ(arr.latency().span, Milliseconds(2));

  // 2 pre-latch + the hold, latch ms included, + the tail
  EXPECT_EQ(arr.samples_cnt_,
            2u + kBGoalHold.count() + kSamplingTailAfterHold.count());
}

/// Test: Latency ms conversion at a non-trivial latch index.
TEST(DelayedRise, LatencyMsTracksLatchIndex) {
  // Latch deep enough into the array that latency_ms is non-trivial — guards
  // the count() / 1'000 conversion at a non-zero, non-boundary index
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(20)},                    // below tgt: ms 0..7
      {kReference + Microseconds(7'500), RawBright(120)},  // above: ms 8..
  });
  board.AdvanceClock(kReference);

  // Target 80, rising direction; latch should land at sample 8
  auto arr = SampleArrayLarge();
  arr.Fill(board, kReference, SubSampleFromCodes(RawBright(80)),
           Direction::kIncrease);

  // latency().span is sample[idx].time() / 1000 — verifies the ms conversion
  EXPECT_TRUE(arr.latency().idx.has_value());
  EXPECT_EQ(arr.latency().idx, 8u);
  EXPECT_EQ(arr.latency().span, Milliseconds(8));

  // 8 pre-latch + the hold, latch ms included, + the tail
  EXPECT_EQ(arr.samples_cnt_,
            8u + kBGoalHold.count() + kSamplingTailAfterHold.count());
}

/// Test: A step inside a ms window lands the crossing inside it.
///
/// The crossing is among the subsamples,
/// while the latency stays that whole ms
/// and the ms median stays the level the window mostly held.
TEST(StepInsideAWindow, CrossingIsPlacedWithinTheMs) {
  // The step at 5,210 μs is in ms 5's window, 4,500 to 5,500, so 355 of
  // the window's 500 reads are still at 50
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(50)},
      {kReference + Microseconds(5'210), RawBright(150)},
  });
  board.AdvanceClock(kReference);

  auto arr = SampleArrayLarge();
  arr.Fill(board, kReference, SubSampleFromCodes(RawBright(100)),
           Direction::kIncrease);

  // Subsample 14 of ms 5 opens at 5,200 with 5 reads at 50 and 20 at
  // 150; the trim drops the 5 low reads, so it's fully at 150 and starts
  // the run, centered 5,225. Its prior, centered 5,175, is at 50, and the
  // goal is their midpoint, so the crossing lands at 5,200: a step inside
  // a subsample's trim snaps to the subsample's edge
  EXPECT_TRUE(arr.latency().idx.has_value());
  EXPECT_EQ(arr.latency().idx, 5u);
  EXPECT_EQ(arr.latency().span, Milliseconds(5));
  EXPECT_EQ(arr.latency().cross_us, Microseconds(5'200));
  EXPECT_EQ(arr.samples_[5].median(), RawBright(50));
}

/// Test: The latency follows the crossing, not the run, into the prior ms.
///
/// A run starting a window straddles the window's edge with its prior,
/// so a crossing interpolated back across the edge may land in the ms
/// before the run's.
TEST(StepOnAWindowEdge, LatencyFollowsTheCrossingIntoThePriorMs) {
  // The step at 5,500 μs opens ms 6's window, so ms 5's last subsample,
  // centered 5,475, is fully at 50 and ms 6's first, centered 5,525, is
  // fully at 150 and starts the run
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(50)},
      {kReference + Microseconds(5'500), RawBright(150)},
  });
  board.AdvanceClock(kReference);

  // A goal a tenth of the way up the step places the crossing a tenth of
  // the way across the pair's 50 μs, at 5,480: in ms 5's window
  auto arr = SampleArrayLarge();
  arr.Fill(board, kReference, SubSampleFromCodes(RawBright(60)),
           Direction::kIncrease);

  EXPECT_EQ(arr.latency().cross_us, Microseconds(5'480));
  EXPECT_TRUE(arr.latency().idx.has_value());
  EXPECT_EQ(arr.latency().idx, 5u);
  EXPECT_EQ(arr.latency().span, Milliseconds(5));

  // The hold still counts from the run's start in ms 6
  EXPECT_EQ(arr.samples_cnt_,
            6u + kBGoalHold.count() + kSamplingTailAfterHold.count());
}

/// Test: The tail follows the ms the hold completes in.
///
/// A run starting partway into its ms completes its hold partway into
/// a later ms: one more sample than a run starting on the ms boundary.
TEST(StepInsideAWindow, TailFollowsTheMsTheHoldCompletesIn) {
  // The same step as above: the run starts at ms 5's subsample 14
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(50)},
      {kReference + Microseconds(5'210), RawBright(150)},
  });
  board.AdvanceClock(kReference);

  auto arr = SampleArrayLarge();
  arr.Fill(board, kReference, SubSampleFromCodes(RawBright(100)),
           Direction::kIncrease);

  // The hold's subsamples reach into ms 5 + hold, and the tail follows
  EXPECT_EQ(arr.latency().idx, 5u);
  EXPECT_EQ(arr.samples_cnt_,
            5u + 1u + kBGoalHold.count() + kSamplingTailAfterHold.count());
}
