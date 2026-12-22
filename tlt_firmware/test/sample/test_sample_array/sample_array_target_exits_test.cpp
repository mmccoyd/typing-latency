// Test exit conditions for SampleArray(..., brightness_tgt, ...).
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include <string>

#include "_shared/board_fake_scripted.h"
#include "_shared/print_text.h"
#include "board/board.h"
#include "config.h"
#include "data_types.h"
#include "pal/board.h"
#include "report/sample_print.h"
#include "sample/latency.h"
#include "sample/ms_window.h"
#include "sample/sample_array.h"
#include "sample/util.h"

using typing_latency_tester::BoardFake;
using typing_latency_tester::BoardFakeScripted;
using typing_latency_tester::Direction;
using typing_latency_tester::kBGoalHold;
using typing_latency_tester::kSamplesSmall;
using typing_latency_tester::kSamplingTailAfterHold;
using typing_latency_tester::LatencyFail;
using typing_latency_tester::PrintText;
using typing_latency_tester::RawBright;
using typing_latency_tester::ReadsError;
using typing_latency_tester::SampleArrayLarge;
using typing_latency_tester::SampleArraySmall;
using typing_latency_tester::SubSampleFromCodes;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::SpanUs;

namespace {
/// The press stamp, well into the stream, that every array here is timed from.
constexpr Microseconds kReference{10'000};
}  // namespace

/// Test: Never crossing a full Small array gives the last sample's latency.
TEST(BelowTargetForever, HasLastSampleLatency) {
  // Brightness stays below target for the full Small array — never satisfies
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(150)},
  });
  board.AdvanceClock(kReference);

  // Target 500, rising direction; brightness stays at 150 — never satisfied
  auto arr = SampleArraySmall();
  arr.Fill(board, kReference, SubSampleFromCodes(RawBright(500)),
           Direction::kIncrease);

  // Loop fills the full Small array
  EXPECT_EQ(arr.samples_cnt_, kSamplesSmall);

  // The last slot as a floor on the latency, with the reason, and no crossing
  ASSERT_TRUE(arr.latency().idx.has_value());
  EXPECT_EQ(*arr.latency().idx, kSamplesSmall - 1);
  ASSERT_TRUE(arr.latency().span.has_value());
  EXPECT_EQ(arr.latency().span->count(), kSamplesSmall - 1);
  EXPECT_EQ(arr.latency().fail, LatencyFail::kNeverCrossed);
  EXPECT_FALSE(arr.bright_fail_.has_value());
  EXPECT_FALSE(arr.latency().cross_us.has_value());

  // On the wire: the last ms beside its reason, and no brightness reason
  PrintText out;
  PrintSamples(out, arr);
  const std::string text = out.Text();
  const std::string latency =
      R"("latency_ms": )" + std::to_string(kSamplesSmall - 1) + ",";
  EXPECT_NE(text.find(latency), std::string::npos) << text;
  EXPECT_NE(text.find(R"("latency_fail_reason": "never_crossed")"),
            std::string::npos)
      << text;
  EXPECT_EQ(text.find("bright_fail_reason"), std::string::npos) << text;
}

/// Test: First subsample already past target; the hold and tail still run.
///
/// There's no crossing to place and so no latency.
TEST(AboveTargetFromStart, StopsAfterHoldAndTail) {
  // Brightness above target from before the reference — latches at index 0
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(175)},
  });
  board.AdvanceClock(kReference);

  // Target 75, rising direction; first subsample already past target
  auto arr = SampleArrayLarge();
  arr.Fill(board, kReference, SubSampleFromCodes(RawBright(75)),
           Direction::kIncrease);

  // Nothing precedes the run to straddle the goal: met at the start
  EXPECT_FALSE(arr.latency().idx.has_value());
  EXPECT_FALSE(arr.latency().span.has_value());
  EXPECT_EQ(arr.latency().fail, LatencyFail::kMetAtStart);
  EXPECT_FALSE(arr.latency().cross_us.has_value());

  // The run starts at ms 0's first subsample, so the hold completes in
  // ms hold - 1 and the tail follows it
  EXPECT_EQ(arr.samples_cnt_,
            0u + kBGoalHold.count() + kSamplingTailAfterHold.count());
}

/// Test: A step in ms 0's first half, before the reference, is no latency.
///
/// It's no crossing to sync to either.
TEST(StepBeforeTheReference, HasNoLatencyOrCrossing) {
  // The rise at 300 μs before the reference is inside ms 0's window, so
  // the run starts at its seventh subsample with a straddling pair, but
  // the crossing they place precedes the press
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(20)},
      {kReference - Microseconds(300), RawBright(175)},
  });
  board.AdvanceClock(kReference);

  auto arr = SampleArrayLarge();
  arr.Fill(board, kReference, SubSampleFromCodes(RawBright(75)),
           Direction::kIncrease);

  EXPECT_FALSE(arr.latency().idx.has_value());
  EXPECT_EQ(arr.latency().fail, LatencyFail::kMetAtStart);
  EXPECT_FALSE(arr.latency().cross_us.has_value());
}

/// Test: A ms the stream can't deliver ends the array there.
///
/// With no sample taken there's no latency,
/// and the wire says so in place of stale samples.
TEST(StreamError, EndsTheArrayWhereItHappens) {
  // A reference older than the fake ring keeps: ms 0 is lapped before any
  // sample lands
  BoardFake board{2};
  board.delayMicroseconds(BoardFake::kRingSpan + SpanUs{5'000});

  auto arr = SampleArrayLarge();
  arr.Fill(board, Microseconds(1'000), SubSampleFromCodes(RawBright(75)),
           Direction::kIncrease);

  // Nothing filled in, so no sample to read a latency from
  EXPECT_EQ(arr.samples_cnt_, 0u);
  EXPECT_FALSE(arr.latency().idx.has_value());
  EXPECT_FALSE(arr.latency().span.has_value());
  EXPECT_EQ(arr.bright_fail_, ReadsError::kLapped);
  EXPECT_EQ(arr.latency().fail, LatencyFail::kSamplingFailed);
  EXPECT_FALSE(arr.latency().cross_us.has_value());

  // On the wire: one null entry per statistic, ms 0, and both reasons
  PrintText out;
  PrintSamples(out, arr, false);
  EXPECT_EQ(out.Text(),
            "    \"bright_mean\"  : [null],\n"
            "    \"bright_median\": [null],\n"
            "    \"bright_mad\"   : [null],\n"
            "    \"bright_ms\"    : [0],\n"
            "    \"latency_ms\": null,\n"
            "    \"bright_fail_reason\": \"lapped\",\n"
            "    \"latency_fail_reason\": \"sampling_failed\"\n");
}
