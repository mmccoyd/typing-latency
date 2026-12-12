// Small timing checks at boot: the clock call, print lines, sensor stream.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_BOARD_METRICS_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_BOARD_METRICS_H_

#include "pal/board.h"
#include "pal/print.h"

namespace typing_latency_tester::impl {

// Each prints its lines inside the hardware metrics document, trailing
// commas on.

/// Prints the mean ns of a `micros()` call and store, over 100 calls.
void PrintMicrosCallTime(Board& board, TltPrint& out);

/// Prints three static lines, then the mean µs each took to print.
void PrintStaticLineTime(Board& board, TltPrint& out);

/// Prints three lines with a value, then the mean µs each took to print.
void PrintDynamicLineTime(Board& board, TltPrint& out);

/// Samples 15 cleaned sensor readings, 1 ms apart, and prints them.
void PrintSensorStream(Board& board, TltPrint& out);

}  // namespace typing_latency_tester::impl

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_BOARD_METRICS_H_
