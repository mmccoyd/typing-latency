// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sample/ms_window.h"

#include <cstring>
#include <functional>

// How the ms histogram works
//
// One bin per 12-bit code, so it's exact at any level with no clamp and
// no window to track: 4,096 `uint16_t`, 8 KB, left zero for the next ms
// by clearing only the bins the ms touched.
// A median is the smallest code whose cumulative count passes the median's
// rank, which from bin 0 would cost a step per code of brightness.
// A coarse level of 64-code bins, one more increment per read,
// finds the coarse bin first and caps the walk at 64 + 64 steps.
// The MAD is a walk outward from the median's bin,
// adding the counts at median ± d until the total passes the same rank:
// exact, with no deviations array and no second pass.
// Both ranks (brightness and MAD) are the upper middle, sorted[count / 2].

namespace typing_latency_tester {

namespace {

/// The ADC's flag for a conversion error, and its 12-bit code below it.
constexpr uint16_t kFlag = 0x8000;
constexpr uint16_t kCodeMask = 0x0fff;

/// The histogram's bins, one per code, and the coarse level over them.
constexpr size_t kCodes = kCodeMask + 1;
constexpr size_t kCoarseWidth = 64;
constexpr size_t kCoarseBins = kCodes / kCoarseWidth;
constinit std::array<uint16_t, kCodes> bins{};
constinit std::array<uint16_t, kCoarseBins> coarse{};

/// Zeros the bins by the coarse level's map of what the ms touched.
///
/// Zeros the fine bins under each nonzero coarse bin, then that coarse bin.
///
/// A clear of all 4,096 took about 50 µs a ms on the 2040; a quiet ms
/// dirties two or three coarse bins, under 5 µs, and a fast edge from A
/// to B about ten. The worst case is every coarse bin touched, reads
/// across the whole range inside one ms, which is the full clear again:
/// never worse than clearing all of it.
void ClearBins() {
  for (size_t c = 0; c < kCoarseBins; ++c) {
    if (coarse[c] != 0) {
      std::memset(&bins[c * kCoarseWidth], 0, kCoarseWidth * sizeof(bins[0]));
      coarse[c] = 0;
    }
  }
}

/// Returns the rank the medians take, sorted[count / 2].
///
/// That's the upper middle of an even count.
constexpr size_t MedianRank(size_t count) { return count / 2; }

/// Returns the smallest code whose cumulative count exceeds `rank`.
///
/// That's sorted[rank], for a rank below the total binned.
uint16_t CodeAtRank(size_t rank) {
  // Coarse first, to within 64 codes
  size_t cumulative = 0;
  size_t coarse_bin = 0;
  for (; coarse_bin < kCoarseBins - 1; ++coarse_bin) {
    if (cumulative + coarse[coarse_bin] > rank) {
      break;
    }
    cumulative += coarse[coarse_bin];
  }
  // Then fine within that bin; the last code is the answer if none before
  size_t code = coarse_bin * kCoarseWidth;
  const size_t end = code + kCoarseWidth - 1;
  for (; code < end; ++code) {
    if (cumulative + bins[code] > rank) {
      break;
    }
    cumulative += bins[code];
  }
  return static_cast<uint16_t>(code);
}

/// Returns the deviation from `median` at `rank`: sorted deviations[rank].
///
/// That's the smallest deviation `d` with more than `rank` reads within it.
uint16_t DeviationAtRank(uint16_t median, size_t rank) {
  size_t cumulative = bins[median];
  size_t d = 0;
  while (cumulative <= rank) {
    ++d;
    if (median >= d) {
      cumulative += bins[median - d];
    }
    if (median + d < kCodes) {
      cumulative += bins[median + d];
    }
  }
  return static_cast<uint16_t>(d);
}

/// A tail of a subsample: its `kSubSampleTrim` lowest or highest reads so far.
///
/// Sorted outward, so the member a new read has to beat is last.
using Tail = std::array<uint16_t, kSubSampleTrim>;

/// Takes `code` into `tail` if it isn't full or `code` beats its last member.
///
/// `beats(a, b)` says `a` lies further out than `b`.
/// The worse members shift along to keep the tail sorted.
template <typename Beats>
void TakeIntoTail(Tail& tail, size_t& n, uint16_t code, Beats beats) {
  size_t j;
  if (n < tail.size()) {
    j = n++;
  } else if (beats(code, tail[n - 1])) {
    j = n - 1;
  } else {
    return;
  }
  while (j > 0 && beats(code, tail[j - 1])) {
    tail[j] = tail[j - 1];
    --j;
  }
  tail[j] = code;
}

/// Returns the trimmed mean of a subsample's unflagged reads.
///
/// The mean is the sum of the middle `kSubSampleScale` by rank,
/// or `fallback` scaled if fewer than that are unflagged.
///
/// One pass sums every read and keeps the two tails; the middle is the sum
/// less them. Past the first few reads most cost two compares and no
/// insert. It stays a pass of its own: folding the ms binning into it
/// timed 35 µs a ms slower on the 2040, the M0+ spilling registers.
CleanedBright SubSample(const uint16_t* reads, RawBright fallback) {
  Tail lows;
  Tail highs;
  size_t n_low = 0;
  size_t n_high = 0;
  size_t count = 0;
  int32_t sum = 0;
  for (size_t i = 0; i < kSubSampleReads; ++i) {
    if ((reads[i] & kFlag) != 0) {
      continue;
    }
    const uint16_t code = reads[i] & kCodeMask;
    sum += code;
    ++count;
    TakeIntoTail(lows, n_low, code, std::less<uint16_t>{});
    TakeIntoTail(highs, n_high, code, std::greater<uint16_t>{});
  }
  if (count < kSubSampleScale) {
    return SubSampleFromCodes(fallback);
  }
  // The trim is what's left over the fixed middle, the low side taking the
  // smaller half: 5 and 5 with all 25 kept, 4 and 5 with one flagged.
  // Both tails are full, since 15 or more were kept, so only each tail's
  // outermost come off.
  const size_t trim = count - kSubSampleScale;
  const size_t low = trim / 2;
  const size_t high = trim - low;
  for (size_t i = 0; i < low; ++i) {
    sum -= lows[i];
  }
  for (size_t i = 0; i < high; ++i) {
    sum -= highs[i];
  }
  // The sum is the value: its unit is one over the count summed
  return CleanedBright{sum};
}

}  // namespace

MsStats MedianMad(const std::array<uint16_t, kReadsPerMs>& reads) {
  // Bin every unflagged read, at both levels, into bins the last ms left
  // zero
  size_t counted = 0;
  for (const uint16_t read : reads) {
    if ((read & kFlag) != 0) {
      continue;
    }
    const uint16_t code = read & kCodeMask;
    ++bins[code];
    ++coarse[code / kCoarseWidth];
    ++counted;
  }

  // The ms median and MAD from the walks; zeros if nothing was binned
  MsStats stats{};
  stats.counted = static_cast<uint16_t>(counted);
  if (counted > 0) {
    const uint16_t code = CodeAtRank(MedianRank(counted));
    stats.median = RawBright{code};
    stats.mad = RawBright{DeviationAtRank(code, MedianRank(counted))};
  }
  ClearBins();
  return stats;
}

std::array<CleanedBright, kSubSamplesPerMs> SubSamples(
    const std::array<uint16_t, kReadsPerMs>& reads, RawBright fallback) {
  // Each from its own 25 reads
  std::array<CleanedBright, kSubSamplesPerMs> subs;
  for (size_t k = 0; k < kSubSamplesPerMs; ++k) {
    subs[k] = SubSample(&reads[k * kSubSampleReads], fallback);
  }
  return subs;
}

MsWindow Reduce(const std::array<uint16_t, kReadsPerMs>& reads,
                impl::SpanUs time) {
  // The histogram half, then the subsamples, falling back on its median
  const MsStats stats = MedianMad(reads);
  MsWindow window{};
  window.flagged = static_cast<uint16_t>(reads.size() - stats.counted);
  window.sub_samples = SubSamples(reads, stats.median);

  // The ms mean is the subsamples' mean in their own unit, rounded half
  // up, none being negative; whole codes wait for the wire
  int32_t sub_sum = 0;
  for (const CleanedBright sub : window.sub_samples) {
    sub_sum += sub.value();
  }
  constexpr auto kSubs = static_cast<int32_t>(kSubSamplesPerMs);
  const CleanedBright mean{(sub_sum + kSubs / 2) / kSubs};
  window.sample = Sample(mean, stats.median, stats.mad, time);
  return window;
}

std::expected<MsWindow, ReadsError> ReduceMs(Board& board,
                                             impl::Microseconds reference,
                                             uint32_t n) {
  std::array<uint16_t, kReadsPerMs> reads;

  // The nth ms window is centered on its stamp, so it opens half a ms before.
  // The stamp is a span from the reference;
  // n counts an array's ms, far below the 32-bit wrap.
  const impl::SpanMs stamp{n};
  const impl::Microseconds start = reference + stamp - impl::SpanUs{500};

  const auto first = board.CopyReads(start, reads);
  if (!first) {
    return std::unexpected(first.error());
  }
  return Reduce(reads, stamp);
}

}  // namespace typing_latency_tester
