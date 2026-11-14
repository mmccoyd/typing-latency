// Test reset on excursion for SampleArray(..., brightness_tgt, ...)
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

namespace {
/// The reference every array here is timed from: a press stamp well into
/// the stream
constexpr Microseconds kReference{10'000};
}  // namespace

/// Test: One-ms dip restarts the in-target wait; latch is the second rise.
TEST(RiseDipRise, IncreaseResetsInTargetCounterOnExcursion) {
  // Rise above target, dip back below for one ms, rise again — confirms
  // a partial run of in-target sub-samples gets cleared on excursion
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(100)},                   // below tgt: ms 0, 1
      {kReference + Microseconds(1'500), RawBright(450)},  // above: ms 2..5
      {kReference + Microseconds(5'500), RawBright(100)},  // dip: ms 6
      {kReference + Microseconds(6'500), RawBright(450)},  // above: ms 7..
  });
  board.AdvanceClock(kReference);

  // Target 300, rising direction; one-ms dip should restart the wait
  const auto arr =
      SampleArrayLarge(board, kReference, SubSampleFromCodes(RawBright(300)),
                       Direction::kIncrease);

  // Latch comes from the second rise (sample 7), not the truncated first
  // run, and the crossing is placed at the second rise: the goal is 200 of
  // the 350 up, so 28 µs past the sub-sample centered 25 µs before it
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 7u);
  EXPECT_EQ(arr.latency_, Milliseconds(7));
  EXPECT_TRUE(arr.has_cross_);
  EXPECT_EQ(arr.cross_us_, Microseconds(6'503));

  // 7 pre-latch + 1 latch + extra satisfying + extra tail
  EXPECT_EQ(arr.samples_cnt_,
            7u + 1u + kBGoalHold.count() + kSamplingTailAfterHold.count());

  // Sanity-check the dip and the ramps on either side
  EXPECT_EQ(arr.samples_[5].Median(), RawBright(450));
  EXPECT_EQ(arr.samples_[6].Median(), RawBright(100));
  EXPECT_EQ(arr.samples_[7].Median(), RawBright(450));
}
