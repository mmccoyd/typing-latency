// Report of system characteristics for use at startup
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_SYSTEM_HARDWARE_METRICS_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_SYSTEM_HARDWARE_METRICS_H_

#include <Print.h>
#include <SerialUART.h>

#include "board/sensor.h"

namespace typing_latency_tester {
namespace impl {

/// Print various time and sensor results, as a JSON document to out argument.
void RunHardwareMetrics(const Sensor& sensor, Print& out = Serial1);

}  // namespace impl
}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_SYSTEM_HARDWARE_METRICS_H_
