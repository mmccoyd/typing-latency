// Test the subsamples SampleArray keeps when built with kSubs.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include "_shared/board_fake_scripted.h"
#include "_shared/print_text.h"
#include "data_types.h"
#include "report/sample_print.h"
#include "sample/ms_window.h"
#include "sample/sample_array.h"
#include "sample/util.h"

using typing_latency_tester::BoardFakeScripted;
using typing_latency_tester::CleanedBright;
using typing_latency_tester::Direction;
using typing_latency_tester::kSamplesLarge;
using typing_latency_tester::kSubSamplesPerMs;
using typing_latency_tester::PrintText;
using typing_latency_tester::RawBright;
using typing_latency_tester::Sample;
using typing_latency_tester::SampleArray;
using typing_latency_tester::SubSampleFromCodes;
using typing_latency_tester::impl::Microseconds;

namespace {
/// The large array, keeping its subsamples.
using SampleArrayLargeSubs = SampleArray<kSamplesLarge, true>;

/// The reference the array is timed from: a press stamp well into the stream.
constexpr Microseconds kReference{10'000};

/// The bytes of the samples, and of every subsample kept beside them.
constexpr size_t kSampleBytes = kSamplesLarge * sizeof(Sample);
constexpr size_t kSubSampleBytes =
    kSamplesLarge * kSubSamplesPerMs * sizeof(uint16_t);

// With kSubs every subsample has room; without, the storage is gone, not
// just unused: what's left beyond the samples, the count, span, and
// derived results, is under two ms's rows.
// An empty std::array still takes a padded byte, so it isn't exactly zero.
static_assert(sizeof(SampleArrayLargeSubs) >= kSampleBytes + kSubSampleBytes,
              "kSubs should keep every subsample.");
static_assert(sizeof(SampleArray<kSamplesLarge, false>) <
                  kSampleBytes + 2 * kSubSamplesPerMs * sizeof(uint16_t),
              "Without kSubs there should be no subsample storage.");

/// Returns the integers of the JSON array on the line naming `key`.
///
/// Returns none when no line names it.
std::vector<int32_t> ArrayField(const std::string& text,
                                const std::string& key) {
  std::vector<int32_t> values;
  const auto at = text.find("\"" + key + "\"");
  if (at == std::string::npos) {
    return values;
  }
  // The array runs from the line's [ to its ]
  const auto open = text.find('[', at);
  const auto close = text.find(']', open);
  std::istringstream items(text.substr(open + 1, close - open - 1));
  for (std::string item; std::getline(items, item, ',');) {
    values.push_back(std::stoi(item));
  }
  return values;
}

/// Returns an array filled through a step from 20 to 175 codes.
///
/// The step is 5 ms after the press:
/// ms 5's window opens at 4,500 μs, so its subsample 10 opens at 5,000,
/// exactly on the step.
template <bool kSubs>
SampleArray<kSamplesLarge, kSubs> FilledThroughStep() {
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(20)},
      {kReference + Microseconds(5'000), RawBright(175)},
  });
  board.AdvanceClock(kReference);
  auto arr = SampleArray<kSamplesLarge, kSubs>();
  arr.Fill(board, kReference, SubSampleFromCodes(RawBright(75)),
           Direction::kIncrease);
  return arr;
}
}  // namespace

/// Test: The kept subsamples are those the crossing saw.
///
/// They're before the reference, either side of a step,
/// and agreeing with each ms mean.
TEST(SubSamples, KeepsEachSubsampleOfEachMs) {
  // Low, then a rise exactly on a subsample boundary, 5 ms after the press:
  // ms 5's window opens at 4,500 μs, so its subsample 10 opens at 5,000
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

  // Ms 0's first subsample is centered 475 μs before the press, still low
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
    EXPECT_EQ(arr.samples_[n].mean(), CleanedBright((sum + kSubs / 2) / kSubs))
        << "ms " << n;
  }
}

/// Test: `Print` sends every kept subsample, flat and ms by ms.
///
/// They're in their own unit, beside the ms fields.
TEST(SubSamples, PrintSendsThemFlat) {
  const auto arr = FilledThroughStep<true>();
  PrintText out;
  PrintSamples(out, arr);
  const auto text = out.Text();

  // A whole set per ms, in the subsample unit
  const auto subs = ArrayField(text, "bright_subsample_mean");
  ASSERT_EQ(subs.size(), arr.samples_cnt_ * kSubSamplesPerMs);
  EXPECT_EQ(subs[0], SubSampleFromCodes(RawBright(20)).value());

  // Ms 5 steps between its subsamples 9 and 10, flat index 20·5 + k
  EXPECT_EQ(subs[(5 * kSubSamplesPerMs) + 9],
            SubSampleFromCodes(RawBright(20)).value());
  EXPECT_EQ(subs[(5 * kSubSamplesPerMs) + 10],
            SubSampleFromCodes(RawBright(175)).value());

  // The fields around it still read, so the commas between them hold
  EXPECT_EQ(ArrayField(text, "bright_ms").size(), arr.samples_cnt_);
  EXPECT_NE(text.find("\"latency_ms\""), std::string::npos);
}

/// Test: Without kSubs, Print leaves the field out.
TEST(SubSamples, PrintWithoutThemLeavesTheFieldOut) {
  const auto arr = FilledThroughStep<false>();
  PrintText out;
  PrintSamples(out, arr);
  EXPECT_EQ(out.Text().find("bright_subsample_mean"), std::string::npos);
}
