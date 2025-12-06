// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "sample_array.h"

#include <climits>
#include <cstdio>

#include "board/log.h"
#include "config.h"

namespace typing_latency_tester {

namespace {
/// Print width of data used within each column, printing out SampleArray
const auto kPrintDataWidth = 3;
/// Samples GetMinMax takes to find A and B ranges
constexpr uint kSamplesToTake{50};
}  // namespace

template <std::size_t N>
SampleArray<N>::SampleArray(Sensor& sensor, impl::Microseconds reference,
                            const std::function<bool(int)>& finished) {
  // Wait until even ms difference, then record bursts
  const auto target = (reference.count() % 1000) + 1000;
  const auto start_low = board.micros().count() % 1000;
  const auto start_delay = (target - start_low) % 1000;
  board.delayMicroseconds(impl::Microseconds(start_delay));
  auto i = 0u;
  for (; i < samples_.max_size(); ++i) {
    // Get burst, then delay till start of next burst
    samples_[i] = Sample(sensor, reference);
    const auto now_low = board.micros().count() % 1000;
    const auto delay = (target - now_low) % 1000;
    board.delayMicroseconds(impl::Microseconds(delay));
    if (finished(samples_[i].Brightness())) {
      break;
    }
  }
  samples_cnt_ = i + 1;
}

template <std::size_t N>
SampleArray<N>::SampleArray(Sensor& sensor, uint n) {
  log::traceln("-- SampleArray(sensor, n): start --");
  // Sample n times
  auto reference = board.micros();
  // Wait until even ms difference, then record bursts
  const auto target = (reference.count() % 1000) + 1000;
  const auto start_low = board.micros().count() % 1000;
  const auto start_delay = (target - start_low) % 1000;
  board.delayMicroseconds(impl::Microseconds(start_delay));
  auto i = 0u;
  for (; i < samples_.max_size(); ++i) {
    // Get burst, then delay till start of next burst
    samples_[i] = Sample(sensor, reference);
    const auto now_low = board.micros().count() % 1000;
    const auto delay = (target - now_low) % 1000;
    board.delayMicroseconds(impl::Microseconds(delay));
    if (i == n) {
      break;
    }
  }
  samples_cnt_ = i + 1;
  log::traceln("-- SampleArray(sensor, n): end --");
}

template <std::size_t N>
SampleArray<N>::SampleArray(Sensor& sensor, impl::Microseconds reference,
                            int brightness_tgt, Direction direction) {
  // Wait until even ms difference, then record samples
  const auto target = (reference.count() % 1000) + 1000;
  const auto start_low = board.micros().count() % 1000;
  const auto start_delay = (target - start_low) % 1000;
  board.delayMicroseconds(impl::Microseconds(start_delay));
  auto satisfied_tgt = false;
  auto in_tgt_cnt = 0;
  auto i = 0u;
  for (; i < samples_.max_size(); ++i) {
    // Get sample
    samples_[i] = Sample(sensor, reference);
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
          // Set attributes
          has_latency_ = true;
          latency_idx_ = i - (in_tgt_cnt - 1);
        }
      }
    }

    // Wait till next sample
    const auto now_low = board.micros().count() % 1000;
    const auto delay = (target - now_low) % 1000;
    board.delayMicroseconds(impl::Microseconds(delay));
  }

  //  Set latency, to worst case if needed
  if (!has_latency_) {
    has_latency_ = true;
    latency_idx_ = samples_.max_size() - 1;
  }
  latency_ = impl::Milliseconds(samples_[latency_idx_].Time().count() / 1000);
}

namespace {
/// Print a line of some info from each burst in the array
template <typename T, std::size_t N>
void PrintLine(const std::array<Sample, N>& burst_array,  //
               const char* format,  /// format string, matched to T
               const std::function<T(const Sample& burst)>& val_fn,  ///
               uint count,                 /// max to print
               const char* row_label = ""  // line label
) {
  // Print label
  if (strlen(row_label)) {
    board.print(row_label);
    board.print(": ");
  }
  // Print all values
  auto cnt_printed = 0u;
  std::array<char, kPrintDataWidth + 1> buff;
  for (const auto& s : burst_array) {
    // Format for width and leading spaces
    const auto val = val_fn(s);
    std::snprintf(buff.data(), buff.size(), format, kPrintDataWidth, val);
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

template <std::size_t N>
void SampleArray<N>::Print() const {
  PrintLine<int>(
      samples_, "%*d", [](const Sample& b) { return b.Brightness(); },
      samples_cnt_, "bright ");
  PrintLine<int>(
      samples_, "%*d", [](const Sample& b) { return b.Mad(); }, samples_cnt_,
      "mad    ");
  PrintLine<uint>(
      samples_, "%*u", [](const Sample& b) { return b.Time().count() / 1000; },
      samples_cnt_, "time_ms");
  if (has_latency_) {
    board.print("Latency ");
    board.println(latency_.count());
  }
}

template <std::size_t N>
void SampleArray<N>::PrintBright(const char* key) const {
  PrintLine<int>(
      samples_, "%*d", [](const Sample& b) { return b.Brightness(); },
      samples_cnt_, key);
}

// === GetMinMax ===

MinMax GetMinMax(Sensor& sensor) {
  int min = INT_MAX;
  int max = INT_MIN;
  // Sample, updating min/max
  uint samples_need = kSamplesToTake;
  auto array = SampleArraySmall(
      //
      sensor, board.micros(),
      // Update min, max as go
      [&](int sample) -> bool {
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
  // array.Print();
  (void)array;

  return {min, max};
}

// Instantiate the array sizes we use

template class SampleArray<kSamplesSmall>;
template class SampleArray<kSamplesLarge>;

}  // namespace typing_latency_tester
