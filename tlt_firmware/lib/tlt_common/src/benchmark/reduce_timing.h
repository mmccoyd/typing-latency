// The reduction's cost per ms window, timed at boot on the live sensor.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_REDUCE_TIMING_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_REDUCE_TIMING_H_

#include "pal/board.h"
#include "pal/print.h"

namespace typing_latency_tester::impl {

/// Times `ReduceMs` on ms windows already in the ring and prints the cost.
///
/// The regression check against the budget in the notes' reduction_cost.md.
/// Prints the first window's raw reads, the min, mean, and max,
/// and the last median as lines inside the hardware metrics document,
/// trailing commas on.
///
/// Waits first for the windows' reads to land, as the report can run right
/// after the stream starts.
void RunReduceTiming(Board& board, TltPrint& out);

}  // namespace typing_latency_tester::impl

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_REDUCE_TIMING_H_
