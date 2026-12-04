// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sample/sample_array.h"

#include <ArduinoLog.h>

#include <algorithm>
#include <cstdio>

#include "config.h"
#include "sample/crossing.h"
#include "sample/ms_window.h"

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

template <std::size_t N, bool kSubs>
void SampleArray<N, kSubs>::Store(uint32_t n, const MsWindow& window) {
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
  // Keep subsamples, when recording them, cast down for storage.
  if constexpr (kSubs) {
    for (size_t k = 0; k < kSubSamplesPerMs; ++k) {
      subsamples_[n][k] = static_cast<uint16_t>(window.sub_samples[k].value());
    }
  }
  ++samples_cnt_;
}

// Each constructor below walks the stream a ms at a time from its
// reference; `ReduceMs` blocks until ms n has landed, and windows asked for
// consecutive n tile, so nothing here times itself against the clock.

template <std::size_t N, bool kSubs>
SampleArray<N, kSubs>::SampleArray(
    Board& board, impl::Microseconds reference,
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

template <std::size_t N, bool kSubs>
SampleArray<N, kSubs>::SampleArray(Board& board, uint n) {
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

template <std::size_t N, bool kSubs>
void SampleArray<N, kSubs>::Fill(Board& board, impl::Microseconds reference,
                                 CleanedBright brightness_tgt,
                                 Direction direction) {
  // Start over, as the array may be reused across transitions
  Reset();

  // Store ms samples, feed each to tracker to decide when crossed and done
  CrossingTracker tracker(brightness_tgt, direction);
  // The last ms to sample, the ms the hold completed in plus the tail
  uint32_t last_idx = 0;
  // For each sample: store, check if done
  for (uint32_t n = 0; n < samples_.max_size(); ++n) {
    const auto window = TakeMs(board, reference, n);
    if (!window) {
      break;
    }
    Store(n, *window);

    // Add subsamples to the tracker until it confirms the crossing,
    // which will be some ms back by then.
    if (!has_latency_ && tracker.AddMs(n, window->sub_samples)) {
      has_latency_ = true;
      last_idx = n + kSamplingTailAfterHold.count();
      // Place the goal crossing between the straddling pair
      const auto cross = tracker.CrossUs();
      // The latency is the ms whose window holds the crossing.
      // If there's nothing before the run to place a crossing, the run's first
      // subsample stands in; it's ms 0's first, so the latency is 0.
      const auto idx = WindowIdxOf(cross.value_or(tracker.RunStartUs()));
      if (idx) {
        latency_idx_ = *idx;
      } else {
        // The tracker's times start at ms 0's first subsample, inside the
        // window, so this is a broken invariant: say so, take the floor
        Log.errorln("Latency placed before ms 0's window; using ms 0");
        latency_idx_ = 0;
      }
      // A crossing before the reference, in ms 0's first half, is a change
      // already under way at the press, not this transition's, so it isn't
      // one to sync the refresh lattice to: `SpanOf` rejects it.
      // The crossing lies within the array's ms, so it fits the span.
      const auto cross_span = cross.and_then(impl::SpanOf);
      if (cross_span) {
        cross_us_ = *cross_span;
        has_cross_ = true;
      }
    }

    // Stop once the tail's last ms is sampled
    if (has_latency_ && n == last_idx) {
      break;
    }
  }

  // Set ms latency, to worst case if needed: the last sample taken, whether
  // the array filled or the stream ended it
  if (!has_latency_) {
    has_latency_ = true;
    latency_idx_ = samples_cnt_ > 0 ? samples_cnt_ - 1 : 0;
  }
  latency_ =
      std::chrono::duration_cast<impl::SpanMs>(samples_[latency_idx_].Time());
}

template <std::size_t N, bool kSubs>
void SampleArray<N, kSubs>::Reset() {
  samples_cnt_ = 0;
  sub_min_ = CleanedBright{0};
  sub_max_ = CleanedBright{0};
  has_latency_ = false;
  latency_idx_ = 0;
  latency_ = impl::SpanMs{0};
  has_cross_ = false;
  cross_us_ = impl::SpanUs{0};
}

namespace {
/// Print array as column aligned
template <typename T, std::size_t N>
void PrintArray(TltPrint& out,                         //
                const std::array<Sample, N>& samples,  //
                const char* format,  /// format string, matched to T
                const std::function<T(const Sample& sample)>& val_fn,  ///
                uint count  /// max to print
) {
  // Print all values
  auto cnt_printed = 0u;
  std::array<char, kPrintDataWidth + 1> buff;
  // Opening [
  out.print("[");
  // For each value
  auto index = 0u;
  for (const auto& v : samples) {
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

template <std::size_t N, bool kSubs>
void SampleArray<N, kSubs>::Print(TltPrint& out, bool trailing_comma) const {
  // Mean first, as the main per-sample reading
  out.print(R"(    "bright_mean"  : )");
  PrintArray<int>(
      out, samples_, "%*d",
      [](const Sample& b) { return CodesFromSubSample(b.Mean()).value(); },
      samples_cnt_);
  out.println(",");

  out.print(R"(    "bright_median": )");
  PrintArray<int>(
      out, samples_, "%*d", [](const Sample& b) { return b.Median().value(); },
      samples_cnt_);
  out.println(",");

  out.print(R"(    "bright_mad"   : )");
  PrintArray<int>(
      out, samples_, "%*d", [](const Sample& b) { return b.Mad().value(); },
      samples_cnt_);
  out.println(",");

  out.print(R"(    "bright_ms"    : )");
  PrintArray<uint>(
      out, samples_, "%*u",
      [](const Sample& b) {
        return std::chrono::duration_cast<impl::SpanMs>(b.Time()).count();
      },
      samples_cnt_);

  // Every subsample, if they were kept
  if constexpr (kSubs) {
    if (samples_cnt_ > 0) {
      out.println(",");
      out.print(R"(    "bright_subsample_mean": [)");
      for (uint32_t n = 0; n < samples_cnt_; ++n) {
        for (size_t k = 0; k < kSubSamplesPerMs; ++k) {
          if (n > 0 || k > 0) {
            out.print(",");
          }
          out.print(static_cast<uint32_t>(subsamples_[n][k]));
        }
      }
      out.print("]");
    }
  }

  if (has_latency_ || trailing_comma) {
    out.println(",");
  } else {
    out.println();
  }

  if (has_latency_) {
    out.print(R"(    "latency_ms": )");
    out.print(latency_.count());
    if (trailing_comma) {
      out.println(",");
    } else {
      out.println();
    }
  }
}

template <std::size_t N, bool kSubs>
void SampleArray<N, kSubs>::PrintBright(TltPrint& out, const char* key) const {
  out.print("    \"");
  out.print(key);
  out.print("\": ");
  // The means, the one statistic the graph plots, in the wire's whole codes
  PrintArray<int>(
      out, samples_, "%*d",
      [](const Sample& b) { return CodesFromSubSample(b.Mean()).value(); },
      samples_cnt_);
}

template <std::size_t N, bool kSubs>
void SampleArray<N, kSubs>::PrintDebug(TltPrint& out) const {
  // Print: Count; first, latency, and last times and brights; cross
  out.print("Sample array: ");
  // Samples cnt
  out.print("cnt: ");
  out.print(samples_cnt_);
  out.print(", ");
  // samp 0
  out.print("samps: {");
  out.print(" [0]: us ");
  out.print(samples_[0].Time().count());
  out.print(" med ");
  out.print(samples_[0].Median().value());
  out.print(", ");
  // samp lat
  if (has_latency_) {
    out.print("[lat]: us ");
    out.print(samples_[latency_idx_].Time().count());
    out.print(" med ");
    out.print(samples_[latency_idx_].Median().value());
    out.print(" ms ");
    out.print(latency_.count());
    out.print(", ");
  }
  // samp cnt - 1
  out.print("[cnt-1]: us ");
  out.print(samples_[samples_cnt_ - 1].Time().count());
  out.print(" med ");
  out.print(samples_[samples_cnt_ - 1].Median().value());
  out.print("}, ");
  // Cross
  if (has_cross_) {
    out.print("cross: us ");
    out.print(cross_us_.count());
    out.print(", ");
  }
  out.println();
}

template <std::size_t N, bool kSubs>
MinMax SampleArray<N, kSubs>::ToMinMax() const {
  return {sub_min_, sub_max_};
}

// Instantiate the array sizes we use

template class SampleArray<kSamplesSmall>;
template class SampleArray<kSamplesLarge, false>;
template class SampleArray<kSamplesLarge, true>;

}  // namespace typing_latency_tester
