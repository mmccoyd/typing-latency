// Test refilling one SampleArray with Fill, as the sampler's static is reused.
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
using typing_latency_tester::LatencyFail;
using typing_latency_tester::RawBright;
using typing_latency_tester::SampleArrayLarge;
using typing_latency_tester::SubSampleFromCodes;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::SpanUs;

namespace {
/// The first fill's reference: a press stamp well into the stream.
constexpr Microseconds kFirstReference{10'000};
/// The second fill's reference, after the brightness has settled high.
constexpr Microseconds kSecondReference{100'000};
}  // namespace

/// Test: A second `Fill` keeps nothing from the first.
///
/// The second has no crossing, and the first had one.
TEST(Refill, SecondFillKeepsNothingFromTheFirst) {
  // Low until a rise 5 ms after the first reference, then high for good
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(20)},
      {kFirstReference + Microseconds(5'000), RawBright(175)},
  });
  board.AdvanceClock(kFirstReference);

  // First fill crosses the goal partway in, spanning low to high
  auto arr = SampleArrayLarge();
  arr.Fill(board, kFirstReference, SubSampleFromCodes(RawBright(75)),
           Direction::kIncrease);
  ASSERT_TRUE(arr.latency().cross_us.has_value());
  ASSERT_GT(arr.latency().idx, 0u);
  ASSERT_EQ(arr.ToMinMax()->min, SubSampleFromCodes(RawBright(20)));

  // Move on to the second reference, where it's already past the goal
  board.delayMicroseconds(SpanUs{(kSecondReference - board.micros()).count()});

  // Second fill into the same array is past the goal at once: no crossing
  arr.Fill(board, kSecondReference, SubSampleFromCodes(RawBright(75)),
           Direction::kIncrease);

  // The crossing and latency are this fill's, not left over
  EXPECT_FALSE(arr.latency().cross_us.has_value());
  EXPECT_FALSE(arr.latency().idx.has_value());
  EXPECT_FALSE(arr.latency().span.has_value());
  EXPECT_EQ(arr.latency().fail, LatencyFail::kMetAtStart);

  // The count restarts, so the hold and tail alone set it
  EXPECT_EQ(arr.samples_cnt_,
            0u + kBGoalHold.count() + kSamplingTailAfterHold.count());

  // The span covers only this fill's subsamples, all high
  EXPECT_EQ(arr.ToMinMax()->min, SubSampleFromCodes(RawBright(175)));
  EXPECT_EQ(arr.ToMinMax()->max, SubSampleFromCodes(RawBright(175)));
}
