// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sample_array.h"

#include <ArduinoLog.h>

#include <algorithm>
#include <cstdio>

#include "config.h"

namespace typing_latency_tester {

namespace {
/// Print width of data used within each column, printing out SampleArray
const auto kPrintDataWidth = 4;

/// Return interpolated time when goal was crossed, between two samples.
///
/// Use: The crossing time is used in recovering monitor refresh rate.
///
/// Inputs:
///
/// - `prior`: Sample short of the goal
/// - `at`: Sample at or past the goal
/// - `target`: Brightness goal
impl::Microseconds InterpolateCross(const Sample& prior, const Sample& at,
                                    Brightness target) {
  // Integer math so the Rust port doesn't inherit soft f64 division.
  // 32-bit math could be used, but it's left as 64-bit.

  // Brightness change in span. If no change in span, return the at.Time
  int32_t bright_change = (at.Median() - prior.Median()).value();
  if (bright_change == 0) {
    return at.Time();  // a valid cheap result for off-spec input
  }
  // Brightness change until the goal is reached, for the numerator below.
  // If brightness change was decreasing, flip both signs
  // so they're both non-negative for the unsigned math below.
  int32_t til_goal = (target - prior.Median()).value();
  if (bright_change < 0) {
    bright_change = -bright_change;
    til_goal = -til_goal;
  }
  // Clamp off-spec input to [0, bright_change], the integer form of [0, 1]
  til_goal = std::clamp(til_goal, int32_t{0}, bright_change);
  // Return prior + span * fraction, in integers to skip soft float.
  // Doing time_span * (til_goal / bright_change)
  // but as (time_span * til_goal) / bright_change.
  // Span is ~1 ms and brightness fits 16 bits, so the product stays far
  // below 64 bits. Division floors, matching the prior double truncation.
  const uint64_t time_span = (at.Time() - prior.Time()).count();
  const uint64_t into_span = (time_span * static_cast<uint64_t>(til_goal)) /
                             static_cast<uint64_t>(bright_change);
  return prior.Time() + impl::Microseconds(into_span);
}
}  // namespace

// All three SampleArray constructors below keep samples 1 ms apart by aligning
// each new sample's start to the same sub-ms phase as `reference`.
// The phase is derived from elapsed time `micros() - reference`, not from
// the absolute `micros()` value.
// As our microseconds are 64-bit, we don't have to worry about wrapping.

template <std::size_t N>
SampleArray<N>::SampleArray(Board& board, impl::Microseconds reference,
                            const std::function<bool(Brightness)>& finished) {
  // Align to the next ms boundary in elapsed time
  auto elapsed = (board.micros() - reference).count();
  const auto start_delay = (1'000 - elapsed % 1'000) % 1'000;
  board.delayMicroseconds(impl::Microseconds(start_delay));
  auto i = 0u;
  for (; i < samples_.max_size(); ++i) {
    // Get burst, then delay till start of next burst
    samples_[i] = Sample(board, reference);
    elapsed = (board.micros() - reference).count();
    const auto delay = (1'000 - elapsed % 1'000) % 1'000;
    board.delayMicroseconds(impl::Microseconds(delay));
    if (finished(samples_[i].Median())) {
      break;
    }
  }
  // Clamp count to max array size. Otherwise never finished sets to n + 1.
  samples_cnt_ = std::min<std::size_t>(i + 1, samples_.max_size());
}

template <std::size_t N>
SampleArray<N>::SampleArray(Board& board, uint n) {
  Log.traceln("-- SampleArray(board, n): start --");
  // Sample n times
  auto reference = board.micros();
  // Align to the next ms boundary in elapsed time (see note above)
  auto elapsed = (board.micros() - reference).count();
  const auto start_delay = (1'000 - elapsed % 1'000) % 1'000;
  board.delayMicroseconds(impl::Microseconds(start_delay));
  auto i = 0u;
  for (; i < samples_.max_size(); ++i) {
    if (i == n) {
      break;
    }
    // Get burst, then delay till start of next burst
    samples_[i] = Sample(board, reference);
    elapsed = (board.micros() - reference).count();
    const auto delay = (1'000 - elapsed % 1'000) % 1'000;
    board.delayMicroseconds(impl::Microseconds(delay));
  }
  samples_cnt_ = i;
  Log.traceln("-- SampleArray(board, n): end --");
}

template <std::size_t N>
SampleArray<N>::SampleArray(Board& board, impl::Microseconds reference,
                            Brightness brightness_tgt, Direction direction) {
  // Align to the next ms boundary in elapsed time (see note above)
  auto elapsed = (board.micros() - reference).count();
  const auto start_delay = (1'000 - elapsed % 1'000) % 1'000;
  board.delayMicroseconds(impl::Microseconds(start_delay));
  auto satisfied_tgt = false;
  auto in_tgt_cnt = 0;
  auto i = 0u;
  for (; i < samples_.max_size(); ++i) {
    // Get sample
    samples_[i] = Sample(board, reference);
    ++samples_cnt_;
    const auto brightness = samples_[i].Median();

    // Stop sampling if satisfied target and have all the extra we need
    if (satisfied_tgt) {
      if (samples_cnt_ - (latency_idx_ + 1) ==
          kSamplesExtraSatisfy + kSamplesExtraTail) {
        break;
      }
    }
    // Check if satisfied target range (or past) long enough
    if (!satisfied_tgt) {
      if (direction == Direction::kIncrease ? brightness < brightness_tgt
                                            : brightness_tgt < brightness) {
        in_tgt_cnt = 0;
      } else {
        ++in_tgt_cnt;
        if (in_tgt_cnt == kSamplesExtraSatisfy) {
          satisfied_tgt = true;
          // Set attributes
          has_latency_ = true;
          latency_idx_ = i - (in_tgt_cnt - 1);
        }
      }
    }

    // Wait till next sample
    elapsed = (board.micros() - reference).count();
    const auto delay = (1'000 - elapsed % 1'000) % 1'000;
    board.delayMicroseconds(impl::Microseconds(delay));
  }

  // Place the goal crossing within its millisecond, by interpolation.
  // Needs a sample before it, so runs before the worst-case fallback.
  if (has_latency_ && latency_idx_ > 0) {
    cross_us_ = InterpolateCross(samples_[latency_idx_ - 1],
                                 samples_[latency_idx_], brightness_tgt);
    has_cross_ = true;
  }

  //  Set latency, to worst case if needed
  if (!has_latency_) {
    has_latency_ = true;
    latency_idx_ = samples_.max_size() - 1;
  }
  latency_ = impl::Milliseconds(samples_[latency_idx_].Time().count() / 1'000);
}

namespace {
/// Print array as column aligned
template <typename T, std::size_t N>
void PrintArray(TltPrint& out,                             //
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
void SampleArray<N>::Print(TltPrint& out, bool trailing_comma) const {
  out.print(R"(    "bright_samples" : )");
  PrintArray<int>(
      out, samples_, "%*d", [](const Sample& b) { return b.Median().value(); },
      samples_cnt_);
  out.println(",");

  out.print(R"(    "mad_samples"    : )");
  PrintArray<int>(
      out, samples_, "%*d", [](const Sample& b) { return b.Mad().value(); },
      samples_cnt_);
  out.println(",");

  out.print(R"(    "time_ms_samples": )");
  PrintArray<uint>(
      out, samples_, "%*u",
      [](const Sample& b) { return b.Time().count() / 1'000; }, samples_cnt_);
  if (has_latency_ || trailing_comma) {
    out.println(",");
  } else {
    out.println();
  }

  if (has_latency_) {
    out.print(R"(    "latency_ms": )");
    out.print(static_cast<uint32_t>(latency_.count()));
    if (trailing_comma) {
      out.println(",");
    } else {
      out.println();
    }
  }
}

template <std::size_t N>
void SampleArray<N>::PrintBright(TltPrint& out, const char* key) const {
  out.print("    \"");
  out.print(key);
  out.print("\": ");
  PrintArray<int>(
      out, samples_, "%*d", [](const Sample& b) { return b.Median().value(); },
      samples_cnt_);
}

template <std::size_t N>
void SampleArray<N>::PrintDebug(TltPrint& out) const {
  // Print: Count; first, latency, and last times and brights; cross
  out.print("Sample array: ");
  // Samples cnt
  out.print("cnt: ");
  out.print(samples_cnt_);
  out.print(", ");
  // samp 0
  out.print("samps: {");
  out.print(" [0]: us ");
  out.print(static_cast<unsigned long>(samples_[0].Time().count()));
  out.print(" med ");
  out.print(samples_[0].Median().value());
  out.print(", ");
  // samp lat
  if (has_latency_) {
    out.print("[lat]: us ");
    out.print(
        static_cast<unsigned long>(samples_[latency_idx_].Time().count()));
    out.print(" med ");
    out.print(samples_[latency_idx_].Median().value());
    out.print(" ms ");
    out.print(static_cast<unsigned long>(latency_.count()));
    out.print(", ");
  }
  // samp cnt - 1
  out.print("[cnt-1]: us ");
  out.print(
      static_cast<unsigned long>(samples_[samples_cnt_ - 1].Time().count()));
  out.print(" med ");
  out.print(samples_[samples_cnt_ - 1].Median().value());
  out.print("}, ");
  // Cross
  if (has_cross_) {
    out.print("cross: us ");
    out.print(static_cast<uint32_t>(cross_us_.count()));
    out.print(", ");
  }
  out.println();
}

template <std::size_t N>
MinMax SampleArray<N>::ToMinMax() const {
  if (samples_cnt_ == 0) {
    return {};
  }
  auto minmax = std::minmax_element(
      samples_.cbegin(), samples_.cbegin() + samples_cnt_,
      [](const Sample& a, const Sample& b) { return a.Median() < b.Median(); });
  return {(*minmax.first).Median(), (*minmax.second).Median()};
}

// Instantiate the array sizes we use

template class SampleArray<kSamplesSmall>;
template class SampleArray<kSamplesLarge>;

}  // namespace typing_latency_tester
