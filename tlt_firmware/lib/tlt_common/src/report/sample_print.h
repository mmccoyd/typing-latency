// Printing a SampleArray, as JSON lines for the wire or as a debug line.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_SAMPLE_PRINT_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_SAMPLE_PRINT_H_

#include <cstddef>
#include <string_view>

#include "pal/print.h"
#include "sample/sample_array.h"

namespace typing_latency_tester {

/// Prints a fill as JSON lines: its samples, latency, and fail reasons.
///
/// Mean, median, and MAD in whole codes; ms; the latency; and any fail
/// reasons.
/// With no sample taken, the three statistics print as `[null]` and the
/// ms as `[0]`. With no latency, it prints as `null` beside its reason.
/// Only for an array `Fill` made, as only a fill sets that reason.
///
/// As indented lines, with newline and default trailing comma, but no braces.
template <std::size_t N, bool kSubs>
void PrintSamples(TltPrint& out, const SampleArray<N, kSubs>& samples,
                  bool trailing_comma = true);

/// Prints the ms means only, in whole codes, as a JSON key and array.
///
/// Prefixed by "    <key>: "; printed as `[null]` if no sample was taken.
/// As an indented line, but with no enclosing braces nor comma newline.
template <std::size_t N, bool kSubs>
void PrintBright(TltPrint& out, const SampleArray<N, kSubs>& samples,
                 std::string_view key);

/// Prints a debug line of the array's contents.
///
/// Count; times and brights of 0, lat, last; cross.
template <std::size_t N, bool kSubs>
void PrintSamplesDebug(TltPrint& out, const SampleArray<N, kSubs>& samples);

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_SAMPLE_PRINT_H_
