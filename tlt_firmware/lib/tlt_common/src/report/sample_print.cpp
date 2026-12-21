// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "report/sample_print.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string_view>

#include "data_types.h"
#include "pal/board.h"
#include "sample/latency.h"
#include "sample/sample.h"

namespace typing_latency_tester {

namespace {
/// Print width of data used within each column, printing out SampleArray.
constexpr auto kPrintDataWidth = 4;

/// Prints array as column aligned, or `empty` with no sample to print.
///
/// The wire's arrays always have an entry, hence the `empty` stand-in.
template <typename T, std::size_t N>
void PrintArray(TltPrint& out,                         //
                const std::array<Sample, N>& samples,  //
                const char* format,  /// format string, matched to T
                const std::function<T(const Sample& sample)>& val_fn,  ///
                size_t count,           /// max to print
                std::string_view empty  /// the whole array, for a count of 0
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
    const int full =
        std::snprintf(buff.data(), buff.size(), format, kPrintDataWidth, val);
    // `snprintf` returns the length of the whole text, even when it cut
    // the text to fit, so the print stops at what the buffer holds.
    const size_t len =
        std::min(static_cast<size_t>(std::max(full, 0)), buff.size() - 1);
    out.print(std::string_view{buff.data(), len});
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
void PrintSamples(TltPrint& out, const SampleArray<N, kSubs>& samples,
                  bool trailing_comma) {
  // Mean first, as the main per-sample reading
  out.print(R"(    "bright_mean"  : )");
  PrintArray<int>(
      out, samples.samples_, "%*d",
      [](const Sample& b) { return CodesFromSubSample(b.mean()).value(); },
      samples.samples_cnt_, "[null]");
  out.println(",");

  out.print(R"(    "bright_median": )");
  PrintArray<int>(
      out, samples.samples_, "%*d",
      [](const Sample& b) { return b.median().value(); }, samples.samples_cnt_,
      "[null]");
  out.println(",");

  out.print(R"(    "bright_mad"   : )");
  PrintArray<int>(
      out, samples.samples_, "%*d",
      [](const Sample& b) { return b.mad().value(); }, samples.samples_cnt_,
      "[null]");
  out.println(",");

  out.print(R"(    "bright_ms"    : )");
  PrintArray<uint32_t>(
      out, samples.samples_, "%*u",
      [](const Sample& b) {
        return std::chrono::duration_cast<impl::SpanMs>(b.time()).count();
      },
      samples.samples_cnt_, "[0]");

  // Every subsample, if they were kept
  if constexpr (kSubs) {
    if (samples.samples_cnt_ > 0) {
      out.println(",");
      out.print(R"(    "bright_subsample_mean": [)");
      for (uint32_t n = 0; n < samples.samples_cnt_; ++n) {
        for (size_t k = 0; k < kSubSamplesPerMs; ++k) {
          if (n > 0 || k > 0) {
            out.print(",");
          }
          out.print(static_cast<uint32_t>(samples.SubSample(n, k).value()));
        }
      }
      out.print("]");
    }
  }

  out.println(",");

  // The latency, or null beside the reason there's none
  out.print(R"(    "latency_ms": )");
  if (samples.latency().span) {
    out.print(samples.latency().span->count());
  } else {
    out.print("null");
  }

  // The reasons, only on a failure
  if (samples.bright_fail_) {
    out.println(",");
    out.print(R"(    "bright_fail_reason": ")");
    out.print(WireName(*samples.bright_fail_));
    out.print("\"");
  }
  if (samples.latency().fail) {
    out.println(",");
    out.print(R"(    "latency_fail_reason": ")");
    out.print(WireName(*samples.latency().fail));
    out.print("\"");
  }

  if (trailing_comma) {
    out.println(",");
  } else {
    out.println();
  }
}

template <std::size_t N, bool kSubs>
void PrintBright(TltPrint& out, const SampleArray<N, kSubs>& samples,
                 std::string_view key) {
  out.print("    \"");
  out.print(key);
  out.print("\": ");
  // The means, the one statistic the graph plots, in the wire's whole codes
  PrintArray<int>(
      out, samples.samples_, "%*d",
      [](const Sample& b) { return CodesFromSubSample(b.mean()).value(); },
      samples.samples_cnt_, "[null]");
}

template <std::size_t N, bool kSubs>
void PrintSamplesDebug(TltPrint& out, const SampleArray<N, kSubs>& samples) {
  // Print: Count; first, latency, and last times and brights; cross
  out.print("Sample array: ");
  // Samples cnt
  out.print("cnt: ");
  out.print(samples.samples_cnt_);
  out.print(", ");
  // samp 0
  out.print("samps: {");
  out.print(" [0]: μs ");
  out.print(samples.samples_[0].time().count());
  out.print(" med ");
  out.print(samples.samples_[0].median().value());
  out.print(", ");
  // samp lat
  if (samples.latency().idx) {
    out.print("[lat]: μs ");
    out.print(samples.samples_[*samples.latency().idx].time().count());
    out.print(" med ");
    out.print(samples.samples_[*samples.latency().idx].median().value());
    out.print(" ms ");
    out.print(samples.latency().span.value_or(impl::SpanMs{0}).count());
    out.print(", ");
  }
  // samp cnt - 1, when there is one
  if (samples.samples_cnt_ > 0) {
    out.print("[cnt-1]: μs ");
    out.print(samples.samples_[samples.samples_cnt_ - 1].time().count());
    out.print(" med ");
    out.print(samples.samples_[samples.samples_cnt_ - 1].median().value());
  }
  out.print("}, ");
  // Cross
  if (samples.latency().cross_us) {
    out.print("cross: μs ");
    out.print(samples.latency().cross_us->count());
    out.print(", ");
  }
  out.println();
}

// Instantiate for the array sizes SampleArray instantiates

template void PrintSamples(TltPrint&, const SampleArray<kSamplesSmall>&, bool);
template void PrintSamples(TltPrint&, const SampleArray<kSamplesLarge, false>&,
                           bool);
template void PrintSamples(TltPrint&, const SampleArray<kSamplesLarge, true>&,
                           bool);

template void PrintBright(TltPrint&, const SampleArray<kSamplesSmall>&,
                          std::string_view);
template void PrintBright(TltPrint&, const SampleArray<kSamplesLarge, false>&,
                          std::string_view);
template void PrintBright(TltPrint&, const SampleArray<kSamplesLarge, true>&,
                          std::string_view);

template void PrintSamplesDebug(TltPrint&, const SampleArray<kSamplesSmall>&);
template void PrintSamplesDebug(TltPrint&,
                                const SampleArray<kSamplesLarge, false>&);
template void PrintSamplesDebug(TltPrint&,
                                const SampleArray<kSamplesLarge, true>&);

}  // namespace typing_latency_tester
