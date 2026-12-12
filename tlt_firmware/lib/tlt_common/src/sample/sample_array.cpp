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

const char* WireName(LatencyFail fail) {
  switch (fail) {
    case LatencyFail::kMetAtStart:
      return "met_at_start";
    case LatencyFail::kSamplingFailed:
      return "sampling_failed";
    case LatencyFail::kNeverCrossed:
      return "never_crossed";
  }
  return "sampling_failed";  // unreachable with a valid enum
}

const char* WireName(ReadsError error) {
  switch (error) {
    case ReadsError::kLapped:
      return "lapped";
    case ReadsError::kOverflowed:
      return "overflowed";
    case ReadsError::kStalled:
      return "stalled";
  }
  return "stalled";  // unreachable with a valid enum; keeps the JSON valid
}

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
      bright_fail_ = window.error();  // could be many, but break at the first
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
      bright_fail_ = window.error();  // could be many, but break at the first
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

  // Whether the tracker has confirmed a run at or past the goal that held
  bool confirmed = false;

  // The last ms to sample, the ms the hold completed in plus the tail
  uint32_t last_idx = 0;

  // For each sample: store, check if done
  for (uint32_t n = 0; n < samples_.max_size(); ++n) {
    const auto window = TakeMs(board, reference, n);

    // Record fail and break if no window
    if (!window) {
      bright_fail_ = window.error();
      break;
    }

    Store(n, *window);

    // Until a held subsample run confirms the crossing,
    // add each ms's subsamples to the tracker
    if (!confirmed && tracker.AddMs(n, window->sub_samples)) {
      // Process the confirmation

      // Flag it confirmed, and note when to end sampling
      confirmed = true;
      last_idx = n + kSamplingTailAfterHold.count();

      // Get the crossing, straddled between subsamples.
      // It's empty if nothing precedes the run, which then began at ms
      // 0's first subsample: the brightness was already past the goal.
      const auto cross = tracker.CrossUs();

      // Get the span of the crossing.
      // It's empty if cross is empty or negative, before the reference
      const auto cross_span = cross.and_then(impl::SpanOf);

      if (cross_span) {
        // A crossing at or after the press, get its time
        cross_us_ = *cross_span;

        // Get the latency index of the crossing
        const auto idx = WindowIdxOf(*cross);
        if (idx) {
          latency_idx_ = *idx;
        } else {
          // Unreachable: a crossing at or after ms 0 is within
          // some ms's window. Log it and take the floor.
          Log.errorln(
              "Crossing at or after the press, yet has no ms window: "
              "using ms 0");
          latency_idx_ = 0;
        }

      } else {
        // No crossing after the press: the brightness was at or past the
        // goal from the first subsample, or crossed it before the press
        latency_fail_ = LatencyFail::kMetAtStart;
      }
    }

    // Stop once the tail's last ms is sampled
    if (confirmed && n == last_idx) {
      break;
    }
  }

  // If not confirmed
  if (!confirmed) {
    // With a bright fail, report no latency.
    if (bright_fail_) {
      latency_fail_ = LatencyFail::kSamplingFailed;
    } else {
      // After running out of array, report the array max index.
      latency_fail_ = LatencyFail::kNeverCrossed;
      latency_idx_ = samples_.max_size() - 1;
    }
  }

  // The ms latency is the time of the sample the crossing fell in
  if (latency_idx_) {
    latency_ = std::chrono::duration_cast<impl::SpanMs>(
        samples_[*latency_idx_].Time());
  }
}

template <std::size_t N, bool kSubs>
void SampleArray<N, kSubs>::Reset() {
  samples_cnt_ = 0;
  sub_min_ = CleanedBright{0};
  sub_max_ = CleanedBright{0};
  bright_fail_.reset();
  latency_idx_.reset();
  latency_.reset();
  latency_fail_.reset();
  cross_us_.reset();
}

namespace {
/// Print array as column aligned, or `empty` when there's no sample to
/// print: the wire's arrays always have an entry.
template <typename T, std::size_t N>
void PrintArray(TltPrint& out,                         //
                const std::array<Sample, N>& samples,  //
                const char* format,  /// format string, matched to T
                const std::function<T(const Sample& sample)>& val_fn,  ///
                uint count,        /// max to print
                const char* empty  /// the whole array, for a count of 0
) {
  // Nothing sampled: the stand-in, not the storage's leftovers
  if (count == 0) {
    out.print(empty);
    return;
  }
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
      samples_cnt_, "[null]");
  out.println(",");

  out.print(R"(    "bright_median": )");
  PrintArray<int>(
      out, samples_, "%*d", [](const Sample& b) { return b.Median().value(); },
      samples_cnt_, "[null]");
  out.println(",");

  out.print(R"(    "bright_mad"   : )");
  PrintArray<int>(
      out, samples_, "%*d", [](const Sample& b) { return b.Mad().value(); },
      samples_cnt_, "[null]");
  out.println(",");

  out.print(R"(    "bright_ms"    : )");
  PrintArray<uint>(
      out, samples_, "%*u",
      [](const Sample& b) {
        return std::chrono::duration_cast<impl::SpanMs>(b.Time()).count();
      },
      samples_cnt_, "[0]");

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

  out.println(",");

  // The latency, or null beside the reason there's none
  out.print(R"(    "latency_ms": )");
  if (latency_) {
    out.print(latency_->count());
  } else {
    out.print("null");
  }

  // The reasons, only on a failure
  if (bright_fail_) {
    out.println(",");
    out.print(R"(    "bright_fail_reason": ")");
    out.print(WireName(*bright_fail_));
    out.print("\"");
  }
  if (latency_fail_) {
    out.println(",");
    out.print(R"(    "latency_fail_reason": ")");
    out.print(WireName(*latency_fail_));
    out.print("\"");
  }

  if (trailing_comma) {
    out.println(",");
  } else {
    out.println();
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
      samples_cnt_, "[null]");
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
  if (latency_idx_) {
    out.print("[lat]: us ");
    out.print(samples_[*latency_idx_].Time().count());
    out.print(" med ");
    out.print(samples_[*latency_idx_].Median().value());
    out.print(" ms ");
    out.print(latency_.value_or(impl::SpanMs{0}).count());
    out.print(", ");
  }
  // samp cnt - 1, when there is one
  if (samples_cnt_ > 0) {
    out.print("[cnt-1]: us ");
    out.print(samples_[samples_cnt_ - 1].Time().count());
    out.print(" med ");
    out.print(samples_[samples_cnt_ - 1].Median().value());
  }
  out.print("}, ");
  // Cross
  if (cross_us_) {
    out.print("cross: us ");
    out.print(cross_us_->count());
    out.print(", ");
  }
  out.println();
}

template <std::size_t N, bool kSubs>
std::optional<MinMax> SampleArray<N, kSubs>::ToMinMax() const {
  // The span starts at zeros, which an empty array would pass off as a range
  if (samples_cnt_ == 0) {
    return std::nullopt;
  }
  return MinMax{sub_min_, sub_max_};
}

// Instantiate the array sizes we use

template class SampleArray<kSamplesSmall>;
template class SampleArray<kSamplesLarge, false>;
template class SampleArray<kSamplesLarge, true>;

}  // namespace typing_latency_tester
