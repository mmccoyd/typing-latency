// Report of system characteristics for use at startup
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_SYSTEM_HARDWARE_METRICS_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_SYSTEM_HARDWARE_METRICS_H_

#include "board/sensor.h"

namespace typing_latency_tester {
namespace impl {

/// Serial print various timing and sensor results, as a JSON document.
void RunHardwareMetrics(const Sensor& sensor);

}  // namespace impl
}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_SYSTEM_HARDWARE_METRICS_H_
