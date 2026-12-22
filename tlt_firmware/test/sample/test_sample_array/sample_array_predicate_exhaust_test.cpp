// Test SampleArray(board, reference, finished) when finished() never fires.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "_shared/board_fake_scripted.h"
#include "data_types.h"
#include "sample/sample_array.h"

using typing_latency_tester::BoardFakeScripted;
using typing_latency_tester::kSamplesSmall;
using typing_latency_tester::RawBright;
using typing_latency_tester::SampleArraySmall;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::SpanUs;

/// Test: Predicate==false drives the loop to exhaustion without overshoot.
///
/// `samples_cnt_` doesn't go past the array capacity.
TEST(SampleArrayPredicateExhaust, CountClampsToCapacity) {
  // Any brightness; predicate ignores it.
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(100)},
  });
  board.delayMicroseconds(SpanUs{10'000});

  // finished() returns false forever -> loop runs to max_size().
  const auto arr =
      SampleArraySmall(board, Microseconds(10'000),
                       [](RawBright /*brightness*/) { return false; });

  EXPECT_EQ(arr.samples_cnt_, kSamplesSmall);
}

/// Test: Predicate==true on a sample keeps that sample and stops.
TEST(SampleArrayPredicate, StopsOnTheSampleThatFinishes) {
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(100)},
      {Microseconds(10'000 + 2'500), RawBright(300)},
  });
  board.delayMicroseconds(SpanUs{10'000});

  // Finish on the first sample at or past 200: ms 3
  const auto arr =
      SampleArraySmall(board, Microseconds(10'000),
                       [](RawBright b) { return RawBright(200) <= b; });

  EXPECT_EQ(arr.samples_cnt_, 4u);
  EXPECT_EQ(arr.samples_[3].median(), RawBright(300));
}
