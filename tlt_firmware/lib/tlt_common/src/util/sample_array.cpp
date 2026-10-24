// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "util/sample_array.h"

#include <ArduinoLog.h>

#include <algorithm>
#include <cstdio>

#include "config.h"
#include "util/crossing.h"
#include "util/ms_window.h"

namespace typing_latency_tester {

namespace {
/// Print width of data used within each column, printing out SampleArray
const auto kPrintDataWidth = 4;

/// Reduce ms `n` of the reference, or log why the stream couldn't deliver
/// it. The array ends on the first ms it can't have: the reads from a
/// lapped or overflowed stream aren't times anything can trust.
///
/// An error checking wrapper around `ReduceMs`.
tl::expected<MsWindow, ReadsError> TakeMs(Board& board,
                                          impl::Microseconds reference,
                                          uint32_t n) {
  auto window = ReduceMs(board, reference, n);
  if (!window) {
    Log.warningln("Sample array ends at ms %u: stream error %d", n,
                  static_cast<int>(window.error()));
  }
  return window;
}
}  // namespace

template <std::size_t N>
void SampleArray<N>::Store(uint32_t n, const MsWindow& window) {
  samples_[n] = window.sample;
  // The span starts at the first window's; later ones widen it
  const auto [low, high] = std::minmax_element(window.sub_samples.cbegin(),
                                               window.sub_samples.cend());
  if (samples_cnt_ == 0) {
    sub_min_ = *low;
    sub_max_ = *high;
  } else {
    sub_min_ = std::min(sub_min_, *low);
    sub_max_ = std::max(sub_max_, *high);
  }
  ++samples_cnt_;
}

// Each constructor below walks the stream a ms at a time from its
// reference; `ReduceMs` blocks until ms n has landed, and windows asked for
// consecutive n tile, so nothing here times itself against the clock.

template <std::size_t N>
SampleArray<N>::SampleArray(Board& board, impl::Microseconds reference,
                            const std::function<bool(RawBright)>& finished) {
  for (uint32_t n = 0; n < samples_.max_size(); ++n) {
    const auto window = TakeMs(board, reference, n);
    if (!window) {
      break;
    }
    Store(n, *window);
    if (finished(samples_[n].Median())) {
      break;
    }
  }
}

template <std::size_t N>
SampleArray<N>::SampleArray(Board& board, uint n) {
  Log.traceln("-- SampleArray(board, n): start --");
  // Sample n times, from now
  const auto reference = board.micros();
  const auto count = std::min<std::size_t>(n, samples_.max_size());
  for (uint32_t i = 0; i < count; ++i) {
    const auto window = TakeMs(board, reference, i);
    if (!window) {
      break;
    }
    Store(i, *window);
  }
  Log.traceln("-- SampleArray(board, n): end --");
}

template <std::size_t N>
SampleArray<N>::SampleArray(Board& board, impl::Microseconds reference,
                            CleanedBright brightness_tgt, Direction direction) {
  // Store ms samples, feed each to tracker to decide when crossed and done
  CrossingTracker tracker(brightness_tgt, direction);
  // For each sample: store, check if done
  for (uint32_t n = 0; n < samples_.max_size(); ++n) {
    const auto window = TakeMs(board, reference, n);
    if (!window) {
      break;
    }
    Store(n, *window);

    // Feed the tracker until it confirms the crossing; the latency is the
    // ms the confirmed run began in, some ms back by now
    if (!has_latency_ && tracker.Feed(n, window->sub_samples)) {
      has_latency_ = true;
      latency_idx_ = tracker.RunStartMs();
      // Place the goal crossing between the straddling pair.
      // A crossing before the reference, in ms 0's first half, is a change
      // already under way at the press, not this transition's, so it isn't
      // one to sync the refresh lattice to.
      const auto cross = tracker.CrossUs();
      if (cross && *cross >= 0) {
        cross_us_ = impl::Microseconds(static_cast<uint64_t>(*cross));
        has_cross_ = true;
      }
    }

    // Stop once past the latency by the satisfying wait and the extra tail
    if (has_latency_ && samples_cnt_ - (latency_idx_ + 1) ==
                            kSamplesExtraSatisfy + kSamplesExtraTail) {
      break;
    }
  }

  // Set ms latency, to worst case if needed: the last sample taken, whether
  // the array filled or the stream ended it
  if (!has_latency_) {
    has_latency_ = true;
    latency_idx_ = samples_cnt_ > 0 ? samples_cnt_ - 1 : 0;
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

  // The mean keeps sub-code steps inside; the wire carries whole codes
  out.print(R"(    "mean_samples"   : )");
  PrintArray<int>(
      out, samples_, "%*d",
      [](const Sample& b) { return CodesFromSubSample(b.Mean()).value(); },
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
  // The means, the one statistic the graph plots, in the wire's whole codes
  PrintArray<int>(
      out, samples_, "%*d",
      [](const Sample& b) { return CodesFromSubSample(b.Mean()).value(); },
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
  return {sub_min_, sub_max_};
}

// Instantiate the array sizes we use

template class SampleArray<kSamplesSmall>;
template class SampleArray<kSamplesLarge>;

}  // namespace typing_latency_tester
