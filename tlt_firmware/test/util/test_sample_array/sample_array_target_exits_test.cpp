// Test exit conditions for SampleArray(..., brightness_tgt, ...)
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "board/board.h"
#include "board_fake_scripted.h"
#include "config.h"
#include "data_types.h"
#include "util/ms_window.h"
#include "util/sample_array.h"
#include "util/util.h"

using typing_latency_tester::BoardFake;
using typing_latency_tester::BoardFakeScripted;
using typing_latency_tester::Brightness;
using typing_latency_tester::Direction;
using typing_latency_tester::kSamplesSmall;
using typing_latency_tester::SampleArrayLarge;
using typing_latency_tester::SampleArraySmall;
using typing_latency_tester::SubSampleFromCodes;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::Milliseconds;

namespace {
/// The reference every array here is timed from: a press stamp well into
/// the stream
constexpr Microseconds kReference{10'000};
}  // namespace

/// Test: Never satisfies target across full Small array; falls back to worst
/// case.
TEST(BelowTargetForever, FallsBackToWorstCaseLatency) {
  // Brightness stays below target for the full Small array — never satisfies
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), Brightness(150)},
  });
  board.delayMicroseconds(kReference);

  // Target 500, rising direction; brightness stays at 150 — never satisfied
  const auto arr = SampleArraySmall(board, kReference,
                                    SubSampleFromCodes(Brightness(500)),
                                    Direction::kIncrease);

  // Loop fills the full Small array
  EXPECT_EQ(arr.samples_cnt_, kSamplesSmall);

  // Worst-case fallback: latency_idx_ pinned to last slot, latency_ from time
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, kSamplesSmall - 1);
  EXPECT_EQ(arr.latency_, Milliseconds(kSamplesSmall - 1));
  EXPECT_FALSE(arr.has_cross_);
}

/// Test: First sub-sample already past target; latches at index 0 with no
/// crossing to place.
TEST(AboveTargetFromStart, StopsAfterSatisfyAndExtraWindow) {
  // Brightness above target from before the reference — latches at index 0
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), Brightness(175)},
  });
  board.delayMicroseconds(kReference);

  // Target 75, rising direction; first sub-sample already past target
  const auto arr = SampleArrayLarge(board, kReference,
                                    SubSampleFromCodes(Brightness(75)),
                                    Direction::kIncrease);

  // Latch is sample 0, and nothing precedes the run to straddle the goal
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 0u);
  EXPECT_EQ(arr.latency_, Milliseconds(0));
  EXPECT_FALSE(arr.has_cross_);

  // Stops once samples_cnt_ - (latency_idx_ + 1) ==
  // kSamplesExtraSatisfy + kSamplesExtraTail
  EXPECT_EQ(arr.samples_cnt_,
            0u + 1u + kSamplesExtraSatisfy + kSamplesExtraTail);
}

/// Test: A step in ms 0's first half, before the reference, latches at
/// index 0 but is no crossing to sync to.
TEST(StepBeforeTheReference, LatchesWithoutACrossing) {
  // The rise at 300 µs before the reference is inside ms 0's window, so
  // the run starts at its seventh sub-sample with a straddling pair, but
  // the crossing they place precedes the press
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), Brightness(20)},
      {kReference - Microseconds(300), Brightness(175)},
  });
  board.delayMicroseconds(kReference);

  const auto arr = SampleArrayLarge(board, kReference,
                                    SubSampleFromCodes(Brightness(75)),
                                    Direction::kIncrease);

  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 0u);
  EXPECT_FALSE(arr.has_cross_);
}

/// Test: A ms the stream can't deliver ends the array there, with the
/// worst-case latency on the last ms taken.
TEST(StreamError, EndsTheArrayWhereItHappens) {
  // A reference older than the fake ring keeps: ms 0 is lapped before any
  // sample lands
  BoardFake board{2};
  board.delayMicroseconds(BoardFake::kRingSpan + Microseconds(5'000));

  const auto arr = SampleArrayLarge(board, Microseconds(1'000),
                                    SubSampleFromCodes(Brightness(75)),
                                    Direction::kIncrease);

  // Nothing filled in; the fallback pins the latency to the one slot there is
  EXPECT_EQ(arr.samples_cnt_, 0u);
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 0u);
  EXPECT_FALSE(arr.has_cross_);
}
