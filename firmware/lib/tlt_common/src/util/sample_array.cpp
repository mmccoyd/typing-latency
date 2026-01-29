// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sample_array.h"

#include <ArduinoLog.h>

#include <algorithm>
#include <cstdio>

#include "board/board.h"
#include "config.h"

namespace typing_latency_tester {

namespace {
/// Print width of data used within each column, printing out SampleArray
const auto kPrintDataWidth = 4;
}  // namespace

template <std::size_t N>
SampleArray<N>::SampleArray(const Sensor& sensor, impl::Microseconds reference,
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
SampleArray<N>::SampleArray(const Sensor& sensor, uint n) {
  Log.traceln("-- SampleArray(sensor, n): start --");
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
  Log.traceln("-- SampleArray(sensor, n): end --");
}

template <std::size_t N>
SampleArray<N>::SampleArray(const Sensor& sensor, impl::Microseconds reference,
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
/// Print array as column aligned
template <typename T, std::size_t N>
void PrintArray(arduino::Print& out,                       //
                const std::array<Sample, N>& burst_array,  //
                const char* format,  /// format string, matched to T
                const std::function<T(const Sample& burst)>& val_fn,  ///
                uint count  /// max to print
) {
  // Print all values
  auto cnt_printed = 0u;
  std::array<char, kPrintDataWidth + 1> buff;
  // Opening [
  out.print("[");
  // For each value
  auto index = 0u;
  for (const auto& v : burst_array) {
    // Format for width and leading spaces -> "  3" or "122"
    const auto val = val_fn(v);
    std::snprintf(buff.data(), buff.size(), format, kPrintDataWidth, val);
    out.print(buff.data());
    // Break out if printed all we should
    ++cnt_printed;
    if (cnt_printed == count) {
      break;
    }
    // Comma separate
    if (index < N - 1) {
      out.print(",");
    }
    ++index;
  }
  // Ending ]
  out.print("]");
}
}  // namespace

template <std::size_t N>
void SampleArray<N>::Print(arduino::Print& out, bool trailing_comma) const {
  out.print(R"(    "bright" : )");
  PrintArray<int>(
      out, samples_, "%*d", [](const Sample& b) { return b.Brightness(); },
      samples_cnt_);
  out.println(",");

  out.print(R"(    "mad"    : )");
  PrintArray<int>(
      out, samples_, "%*d", [](const Sample& b) { return b.Mad(); },
      samples_cnt_);
  out.println(",");

  out.print(R"(    "time_ms": )");
  PrintArray<uint>(
      out, samples_, "%*u",
      [](const Sample& b) { return b.Time().count() / 1000; }, samples_cnt_);
  if (has_latency_ || trailing_comma) {
    out.println(",");
  } else {
    out.println();
  }

  if (has_latency_) {
    out.print(R"(    "latency": )");
    out.print(latency_.count());
    if (trailing_comma) {
      out.println(",");
    } else {
      out.println();
    }
  }
}

template <std::size_t N>
void SampleArray<N>::PrintBright(arduino::Print& out, const char* key) const {
  out.print("    \"");
  out.print(key);
  out.print("\": ");
  PrintArray<int>(
      out, samples_, "%*d", [](const Sample& b) { return b.Brightness(); },
      samples_cnt_);
}

template <std::size_t N>
MinMax SampleArray<N>::ToMinMax() const {
  if (samples_cnt_ == 0) {
    return {0, 0};
  }
  auto minmax = std::minmax_element(samples_.cbegin(),
                                    samples_.cbegin() + samples_cnt_ - 1,
                                    [](const Sample& a, const Sample& b) {
                                      return a.Brightness() < b.Brightness();
                                    });
  return {(*minmax.first).Brightness(), (*minmax.second).Brightness()};
}

// Instantiate the array sizes we use

template class SampleArray<kSamplesSmall>;
template class SampleArray<kSamplesLarge>;

}  // namespace typing_latency_tester
