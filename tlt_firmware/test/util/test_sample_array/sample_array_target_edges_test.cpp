// Test boundary semantics of SampleArray(..., brightness_tgt, ...)
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "board_fake_scripted.h"
#include "config.h"
#include "data_types.h"
#include "util/ms_window.h"
#include "util/sample_array.h"
#include "util/util.h"

using typing_latency_tester::BoardFakeScripted;
using typing_latency_tester::Brightness;
using typing_latency_tester::Direction;
using typing_latency_tester::SampleArrayLarge;
using typing_latency_tester::SubSampleFromCodes;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::Milliseconds;

namespace {
/// The reference every array here is timed from: a press stamp well into
/// the stream
constexpr Microseconds kReference{10'000};
}  // namespace

/// Test: Hitting and never passing target is sufficient. Increasing.
TEST(RisingStepEqual, IncreaseTreatsExactTargetAsSatisfied) {
  // Rising step that lands exactly on the target. Equality case for kIncrease
  // (short of the goal is strict <, so equal must count as satisfied)
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), Brightness(400)},  // below: ms 0..2
      {kReference + Microseconds(2'500), Brightness(600)},  // at tgt: ms 3..
  });
  board.delayMicroseconds(kReference);

  // Target 600, rising direction; post-step brightness equals tgt exactly
  const auto arr = SampleArrayLarge(board, kReference,
                                    SubSampleFromCodes(Brightness(600)),
                                    Direction::kIncrease);

  // Latch at sample 3 — equal-to-target counts
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 3u);
  EXPECT_EQ(arr.latency_, Milliseconds(3));

  // 3 pre-latch + 1 latch + extra satisfying + extra tail
  EXPECT_EQ(arr.samples_cnt_,
            3u + 1u + kSamplesExtraSatisfy + kSamplesExtraTail);
}

/// Test: Hitting and never passing target is sufficient. Decreasing.
TEST(FallingStepEqual, DecreaseTreatsExactTargetAsSatisfied) {
  // Falling step that lands exactly on the target. Equality case for kDecrease
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), Brightness(900)},  // above: ms 0, 1
      {kReference + Microseconds(1'500), Brightness(700)},  // at tgt: ms 2..
  });
  board.delayMicroseconds(kReference);

  // Target 700, falling direction; short of the goal is tgt < brightness,
  // so equal counts
  const auto arr = SampleArrayLarge(board, kReference,
                                    SubSampleFromCodes(Brightness(700)),
                                    Direction::kDecrease);

  // Latch at sample 2 — equal-to-target satisfies on the falling side too
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 2u);
  EXPECT_EQ(arr.latency_, Milliseconds(2));

  // 2 pre-latch + 1 latch + extra satisfying + extra tail
  EXPECT_EQ(arr.samples_cnt_,
            2u + 1u + kSamplesExtraSatisfy + kSamplesExtraTail);
}

/// Test: Latency ms conversion at a non-trivial latch index.
TEST(DelayedRise, LatencyMsTracksLatchIndex) {
  // Latch deep enough into the array that latency_ms is non-trivial — guards
  // the count() / 1'000 conversion at a non-zero, non-boundary index
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), Brightness(20)},  // below tgt: ms 0..7
      {kReference + Microseconds(7'500), Brightness(120)},  // above: ms 8..
  });
  board.delayMicroseconds(kReference);

  // Target 80, rising direction; latch should land at sample 8
  const auto arr = SampleArrayLarge(board, kReference,
                                    SubSampleFromCodes(Brightness(80)),
                                    Direction::kIncrease);

  // latency_ is sample[idx].Time() / 1000 — verifies the ms conversion
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 8u);
  EXPECT_EQ(arr.latency_, Milliseconds(8));

  // 8 pre-latch + 1 latch + extra satisfying + extra tail
  EXPECT_EQ(arr.samples_cnt_,
            8u + 1u + kSamplesExtraSatisfy + kSamplesExtraTail);
}

/// Test: A step inside a ms window lands the crossing inside it, among
/// the sub-samples, while the latency stays that whole ms and the ms
/// median stays the level the window mostly held.
TEST(StepInsideAWindow, CrossingIsPlacedWithinTheMs) {
  // The step at 5,210 µs is in ms 5's window, 4,500 to 5,500, so 355 of
  // the window's 500 reads are still at 50
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), Brightness(50)},
      {kReference + Microseconds(5'210), Brightness(150)},
  });
  board.delayMicroseconds(kReference);

  const auto arr = SampleArrayLarge(board, kReference,
                                    SubSampleFromCodes(Brightness(100)),
                                    Direction::kIncrease);

  // Sub-sample 14 of ms 5 opens at 5,200 with 5 reads at 50 and 20 at
  // 150; the trim drops the 5 low reads, so it's fully at 150 and starts
  // the run, centered 5,225. Its prior, centered 5,175, is at 50, and the
  // goal is their midpoint, so the crossing lands at 5,200: a step inside
  // a sub-sample's trim snaps to the sub-sample's edge
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 5u);
  EXPECT_EQ(arr.latency_, Milliseconds(5));
  EXPECT_TRUE(arr.has_cross_);
  EXPECT_EQ(arr.cross_us_, Microseconds(5'200));
  EXPECT_EQ(arr.samples_[5].Median(), Brightness(50));
}
