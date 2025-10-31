// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "sample.h"

#include <algorithm>
#include <climits>
#include <cstdio>

namespace typing_latency_tester {

namespace {
/// Sensor readings SampleBurst takes
constexpr auto kBurstSamples = 9;
/// Delay between SampleBurst readings (at minimum)
constexpr auto kMicroDelay = impl::Microseconds(50);
/// Samples GetMinMax takes to find A and B ranges
constexpr uint kSamplesToTake{50};
}  // namespace

// === Sample ===

Sample::Sample(impl::Microseconds reference)
    : time_(board.micros() - reference) {
  constexpr auto mid_idx = kBurstSamples / 2;
  // Get samples
  std::array<int, kBurstSamples> samps;
  for (auto& samp : samps) {
    samp = board.analogRead();
    board.delayMicroseconds(kMicroDelay);
  }
  // Save median
  std::sort(samps.begin(), samps.end());
  brightness_ = samps[mid_idx];
  // Convert to absolute deviations from median
  std::transform(samps.begin(), samps.end(), samps.begin(),
                 [&](int samp) { return abs(samp - brightness_); });
  // Save median absolute deviation
  std::sort(samps.begin(), samps.end());
  mad_ = samps[mid_idx];
}

// === SampleArray ===

SampleArray::SampleArray(impl::Microseconds reference,
                         const std::function<bool(int)>& finished) {
  // Wait until even ms difference, then record bursts
  const auto target = (reference.count() % 1000) + 1000;
  const auto start_low = board.micros().count() % 1000;
  const auto start_delay = (target - start_low) % 1000;
  board.delayMicroseconds(impl::Microseconds(start_delay));
  auto i = 0;
  for (; i < kArrayBursts; ++i) {
    // Get burst, then delay till start of next burst
    samples_[i] = Sample(reference);
    const auto now_low = board.micros().count() % 1000;
    const auto delay = (target - now_low) % 1000;
    board.delayMicroseconds(impl::Microseconds(delay));
    if (finished(samples_[i].Brightness())) {
      break;
    }
  }
  samples_cnt_ = i + 1;
}

SampleArray::SampleArray(impl::Microseconds reference, int brightness_tgt,
                         Direction direction) {
  // Wait until even ms difference, then record samples
  const auto target = (reference.count() % 1000) + 1000;
  const auto start_low = board.micros().count() % 1000;
  const auto start_delay = (target - start_low) % 1000;
  board.delayMicroseconds(impl::Microseconds(start_delay));
  auto satisfied_tgt = false;
  auto in_tgt_cnt = 0;
  auto i = 0;
  for (; i < kArrayBursts; ++i) {
    // Get sample
    samples_[i] = Sample(reference);
    ++samples_cnt_;
    const auto brightness = samples_[i].Brightness();

    // Stop sampling if satisfied target and have all the extra we need
    if (satisfied_tgt) {
      if (samples_cnt_ - (latency_idx_ + 1) ==
          kSamplesNeedToSatisfy + kSamplesExtra) {
        break;
      }
    }
    // Check if satisfied target range (or past) long enough
    if (!satisfied_tgt) {
      if (direction == Direction::kIncrease ? brightness < brightness_tgt
                                            : brightness > brightness_tgt) {
        in_tgt_cnt = 0;
      } else {
        ++in_tgt_cnt;
        if (in_tgt_cnt == kSamplesNeedToSatisfy) {
          satisfied_tgt = true;
          latency_idx_ = i - (in_tgt_cnt - 1);
          has_latency_ = true;
        }
      }
    }

    // Wait till next sample
    const auto now_low = board.micros().count() % 1000;
    const auto delay = (target - now_low) % 1000;
    board.delayMicroseconds(impl::Microseconds(delay));
  }
}

namespace {
/// Width of data used within each column, printing out SampleBurstArray
const auto kDataWidth = 3;

/// Print a line of some info from each burst in the array
template <typename T>
void PrintLine(
    const std::array<Sample, SampleArray::kArrayBursts>& burst_array,  //
    const char* format,  /// format string, matched to T
    const std::function<T(const Sample& burst)>& val_fn,  ///
    uint count,                                           /// max to print
    const char* row_label = ""                            // line label
) {
  // Print label
  if (strlen(row_label)) {
    board.print(row_label);
    board.print(": ");
  }
  // Print all values
  auto cnt_printed = 0u;
  std::array<char, kDataWidth + 1> buff;
  for (const auto& s : burst_array) {
    // Format for width and leading spaces
    const auto val = val_fn(s);
    std::snprintf(buff.data(), buff.size(), format, kDataWidth, val);
    board.print(buff.data());
    board.print(" ");
    // Break out if printed all we should
    ++cnt_printed;
    if (cnt_printed == count) {
      break;
    }
  }
  board.println();
}
}  // namespace

void SampleArray::Print() const {
  PrintLine<int>(
      samples_, "%*d", [](const Sample& b) { return b.Brightness(); },
      samples_cnt_, "median ");
  PrintLine<int>(
      samples_, "%*d", [](const Sample& b) { return b.Mad(); }, samples_cnt_,
      "MAD    ");
  PrintLine<uint>(
      samples_, "%*u", [](const Sample& b) { return b.Time().count() / 1000; },
      samples_cnt_, "time_ms");
  if (has_latency_) {
    board.print("Latency ");
    board.println(samples_[latency_idx_].Time().count() / 1000);
  }
}

// === GetMinMax ===

MinMax GetMinMax() {
  int min = INT_MAX;
  int max = INT_MIN;
  // Sample, updating min/max
  uint samples_need = kSamplesToTake;
  auto array = SampleArray(board.micros(), [&](int sample) -> bool {
    if (sample < min) {
      min = sample;
    }
    if (sample > max) {
      max = sample;
    }
    --samples_need;
    return samples_need == 0;
  });
  // Debug/info print of array
  array.Print();
  (void)array;

  return {min, max};
}

}  // namespace typing_latency_tester
