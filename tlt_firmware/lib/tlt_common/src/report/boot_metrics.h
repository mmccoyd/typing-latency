// Report of system characteristics for use at startup over UART.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_BOOT_METRICS_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_BOOT_METRICS_H_

#include "pal/board.h"
#include "pal/print.h"

namespace typing_latency_tester::impl {

/// Prints various time and sensor results, as a JSON document to out argument.
void RunBootMetrics(Board& board, TltPrint& out);

}  // namespace typing_latency_tester::impl

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_BOOT_METRICS_H_
