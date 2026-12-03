// Test the subsamples SampleArray keeps when built with kSubs
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include <cstdint>

#include "board_fake_scripted.h"
#include "data_types.h"
#include "sample/ms_window.h"
#include "sample/sample_array.h"
#include "sample/util.h"

using typing_latency_tester::BoardFakeScripted;
using typing_latency_tester::CleanedBright;
using typing_latency_tester::Direction;
using typing_latency_tester::kSamplesLarge;
using typing_latency_tester::kSubSamplesPerMs;
using typing_latency_tester::RawBright;
using typing_latency_tester::Sample;
using typing_latency_tester::SampleArray;
using typing_latency_tester::SubSampleFromCodes;
using typing_latency_tester::impl::Microseconds;

namespace {
/// The large array, keeping its subsamples
using SampleArrayLargeSubs = SampleArray<kSamplesLarge, true>;

/// The reference the array is timed from: a press stamp well into the stream
constexpr Microseconds kReference{10'000};

/// The bytes of the samples, and of every subsample kept beside them
constexpr size_t kSampleBytes = kSamplesLarge * sizeof(Sample);
constexpr size_t kSubSampleBytes =
    kSamplesLarge * kSubSamplesPerMs * sizeof(uint16_t);

// With kSubs every subsample has room; without, the storage is gone, not
// just unused: what's left beyond the samples is under one ms's row.
// An empty std::array still takes a padded byte, so it isn't exactly zero.
static_assert(sizeof(SampleArrayLargeSubs) >= kSampleBytes + kSubSampleBytes,
              "kSubs should keep every subsample.");
static_assert(sizeof(SampleArray<kSamplesLarge, false>) <
                  kSampleBytes + kSubSamplesPerMs * sizeof(uint16_t),
              "Without kSubs there should be no subsample storage.");
}  // namespace

/// Test: The kept subsamples are those the crossing saw: before the
/// reference, either side of a step, and agreeing with each ms mean.
TEST(SubSamples, KeepsEachSubsampleOfEachMs) {
  // Low, then a rise exactly on a subsample boundary, 5 ms after the press:
  // ms 5's window opens at 4,500 µs, so its subsample 10 opens at 5,000
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(20)},
      {kReference + Microseconds(5'000), RawBright(175)},
  });
  board.AdvanceClock(kReference);

  auto arr = SampleArrayLargeSubs();
  arr.Fill(board, kReference, SubSampleFromCodes(RawBright(75)),
           Direction::kIncrease);
  ASSERT_GT(arr.samples_cnt_, 6u);

  // Ms 0's first subsample is centered 475 µs before the press, still low
  EXPECT_EQ(arr.SubSample(0, 0), SubSampleFromCodes(RawBright(20)));

  // Ms 5 steps between its subsamples 9 and 10
  EXPECT_EQ(arr.SubSample(5, 9), SubSampleFromCodes(RawBright(20)));
  EXPECT_EQ(arr.SubSample(5, 10), SubSampleFromCodes(RawBright(175)));
  EXPECT_EQ(arr.SubSample(6, 0), SubSampleFromCodes(RawBright(175)));

  // Each ms mean is the rounded mean of its kept subsamples
  constexpr auto kSubs = static_cast<int32_t>(kSubSamplesPerMs);
  for (uint32_t n = 0; n < arr.samples_cnt_; ++n) {
    int32_t sum = 0;
    for (size_t k = 0; k < kSubSamplesPerMs; ++k) {
      sum += arr.SubSample(n, k).value();
    }
    EXPECT_EQ(arr.samples_[n].Mean(), CleanedBright((sum + kSubs / 2) / kSubs))
        << "ms " << n;
  }
}
