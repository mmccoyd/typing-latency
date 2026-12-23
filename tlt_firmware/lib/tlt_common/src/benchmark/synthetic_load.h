// The sampling loop's cost per ms, timed at boot on synthetic sensor data.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// The printout: twelve lines in the hardware metrics document, three per
// scenario: one per span alignment, and a split line after both.
// An alignment line, such as this from a Tiny 2040,
// with extra newlines and spaces added for clarity:
//
//     "Synthetic ramp,   odd:
//      per ms,         copy min mean max μs;     ms latency":
//      "542 593 707;   53 54 58;                 36 5",
//
// (one line on the wire). Read the key and its value as:
//
// -   Scenario: `steady`, `ramp`, `pwm`, or `fast`, the shapes in the
//     .cpp. Steady never reaches its goal, so its array fills.
// -   Alignment: `even` spans start on a word-aligned read, so the copy
//     takes the ROM `memcpy`'s word path; `odd` ones start a read later,
//     on the byte path. Every other cost sees the same shift.
// -   `per ms`: μs from one ms's `CopyReads` to the next, so the copy,
//     `Reduce`, the array's store, and the crossing tracker, plus whatever
//     interrupts landed. Against the 1,000 μs a ms, the mean is the share
//     of core 0 while sampling, and the max the worst single ms, which the
//     ring's 16 ms of slack absorbs.
// -   `copy`: μs of the copy alone, inside the per-ms figure; the even and
//     odd gap is the alignment's cost.
// -   `ms latency`: ms the array took and its `latency_ms`, a check that
//     the run went as a real `ab` would. 600 and 599 for steady, the full
//     array and its worst case; otherwise the latency plus 31 ms, the
//     satisfying hold and the tail.
//
// The split line times `Reduce`'s two halves apart, over the same windows
// the even run took, each on an untimed copy of its reads:
//
//     "Synthetic ramp, split: ms histogram; subsamples min mean max μs":
//         "…; …",
//
// -   `ms histogram`: `MedianMad`, binning the 500 reads at both levels,
//     the median and MAD walks, and the clear; it serves the wire's raw
//     median and MAD and the subsamples' fallback.
// -   `subsamples`: `SubSamples`, the 20 trimmed means and their tails.
// -   What `Reduce` adds over the two, the ms mean and the struct, and the
//     array's store and tracker, are the per-ms figure less the copy and
//     these.

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_SYNTHETIC_LOAD_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_SYNTHETIC_LOAD_H_

#include "pal/board.h"
#include "pal/print.h"

namespace typing_latency_tester::impl {

/// Times a full `SampleArrayLarge` over each synthetic scenario.
///
/// Serves each scenario from a fake ring, at both span alignments,
/// and prints each run's per-ms cost and copy cost as lines inside the
/// hardware metrics document, trailing commas on,
/// as described at the top of this file.
void RunSyntheticLoad(Board& board, TltPrint& out);

}  // namespace typing_latency_tester::impl

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_SYNTHETIC_LOAD_H_
