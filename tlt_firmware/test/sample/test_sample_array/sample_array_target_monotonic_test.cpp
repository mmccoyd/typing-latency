// Monotonic input test of SampleArray(..., brightness_tgt, ...)
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "board_fake_scripted.h"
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
using typing_latency_tester::impl::SpanUs;

namespace {
/// The reference every array here is timed from: a press stamp well into
/// the stream, as ms 0's window opens half a ms before it
constexpr Microseconds kReference{10'000};
}  // namespace

// === Increasing ===

/// Test: Increasing: latency index, latency, crossing, and how many read.
TEST(RisingStep, IncreaseLatchesAtFirstSatisfyingSample) {
  // Board: Low through ms 4, then strictly above the target from ms 5's
  // window on
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(50)},
      {kReference + Microseconds(4'500), RawBright(150)},
  });
  board.AdvanceClock(kReference);

  // Sample with target 100 and rising direction
  const auto arr =
      SampleArrayLarge(board, kReference, SubSampleFromCodes(RawBright(100)),
                       Direction::kIncrease);

  // Latency is 5 ms.
  // First sample at or above target is index 5; the satisfy run starts there
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 5u);
  EXPECT_EQ(arr.latency_, Milliseconds(5));

  // 5 pre-latch + 1 latch + 10 extra satisfying + 40 extra tail = 56
  EXPECT_EQ(arr.samples_cnt_,
            5u + 1u + kBGoalHold.count() + kSamplingTailAfterHold.count());

  // The crossing is placed between the sub-samples straddling the step,
  // centered 25 µs either side of it, so it lands on the step
  EXPECT_TRUE(arr.has_cross_);
  EXPECT_EQ(arr.cross_us_, Microseconds(4'500));

  // Spot-check that the recorded medians track the scripted timeline
  EXPECT_EQ(arr.samples_[0].Median(), RawBright(50));
  EXPECT_EQ(arr.samples_[5].Median(), RawBright(150));
}

/// Test: Reference far from the clock's start: sample times are from the
/// reference, and the step lands the same.
TEST(RisingStepShiftedReference, IncreaseWithReference15000) {
  // Board: Timeline anchored at the reference; sample i sees the
  // brightness at board time 15,000 + i ms
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(50)},
      {Microseconds(15'000 + 4'500), RawBright(150)},
  });

  // Advance the fake clock so "now" == reference; sample 0's Time() is 0
  board.delayMicroseconds(SpanUs{15'000});

  // Sample
  const auto arr = SampleArrayLarge(board, Microseconds(15'000),
                                    SubSampleFromCodes(RawBright(100)),
                                    Direction::kIncrease);

  // Latency is 5 ms
  // Behaves identically as with any reference, as Time() is
  // reference-relative
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 5u);
  EXPECT_EQ(arr.latency_, Milliseconds(5));
  EXPECT_EQ(arr.samples_[5].Time(), Microseconds(5'000));
  EXPECT_EQ(arr.samples_cnt_,
            5u + 1u + kBGoalHold.count() + kSamplingTailAfterHold.count());
}

/// Test: Sub-ms reference time, with the array started after it: the
/// windows center on the reference's ms marks, not on the start.
//
// Reference time will be: 3,200 us.
// With sub-ms phase 200 us (3'200 = 3 ms + 200 us).
//
// Call sample array some time after that; the ms already past are still
// in the stream, so the array starts at ms 0 regardless.
TEST(RisingStepShiftedReference, IncreaseWithReference3200) {
  // Board: Timeline anchored at the reference, with the rising edge
  // between ms 4 and 5 from it
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(50)},
      {Microseconds(3'200 + 4'500), RawBright(150)},
  });

  // Pre-advance 700 us past the reference; the array still opens at ms 0
  board.delayMicroseconds(SpanUs{3'900});

  const auto arr = SampleArrayLarge(board, Microseconds(3'200),
                                    SubSampleFromCodes(RawBright(100)),
                                    Direction::kIncrease);

  // Sample 0's Time() is 0, and the rising edge at +4.5 ms lands in ms 5
  EXPECT_EQ(arr.samples_[0].Time(), Microseconds(0));
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 5u);
  EXPECT_EQ(arr.latency_, Milliseconds(5));
  EXPECT_EQ(arr.samples_cnt_,
            5u + 1u + kBGoalHold.count() + kSamplingTailAfterHold.count());
}

// === Decreasing ===

/// Test: Decreasing: how many read and latency index.
TEST(FallingStep, DecreaseLatchesAtFirstSatisfyingSample) {
  // Board: high through ms 3, then strictly below target from ms 4's
  // window on
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(400)},
      {kReference + Microseconds(3'500), RawBright(180)},
  });
  board.AdvanceClock(kReference);

  // Construct with target 250 and falling direction
  const auto arr =
      SampleArrayLarge(board, kReference, SubSampleFromCodes(RawBright(250)),
                       Direction::kDecrease);

  // First sample at or below target is index 4; the satisfy run starts there
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 4u);
  EXPECT_EQ(arr.latency_, Milliseconds(4));

  // 4 pre-latch + 1 latch + 10 extra satisfying + 40 extra tail = 55
  EXPECT_EQ(arr.samples_cnt_,
            4u + 1u + kBGoalHold.count() + kSamplingTailAfterHold.count());

  // The fall is placed the same way as a rise, linearly between the
  // straddling sub-samples' levels: the goal is 150 of the 220 down from
  // 400 to 180, so 34 µs past the sub-sample centered 25 µs before the step
  EXPECT_TRUE(arr.has_cross_);
  EXPECT_EQ(arr.cross_us_, Microseconds(3'509));

  // Spot-check the medians on either side of the falling edge
  EXPECT_EQ(arr.samples_[0].Median(), RawBright(400));
  EXPECT_EQ(arr.samples_[4].Median(), RawBright(180));
}
