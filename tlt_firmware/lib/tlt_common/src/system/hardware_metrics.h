// Report of system characteristics for use at startup
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SYSTEM_HARDWARE_METRICS_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SYSTEM_HARDWARE_METRICS_H_

#include <Print.h>

#include "pal/sensor.h"

namespace typing_latency_tester {
namespace impl {

/// Print various time and sensor results, as a JSON document to out argument.
void RunHardwareMetrics(const Sensor& sensor, Print& out);

}  // namespace impl
}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SYSTEM_HARDWARE_METRICS_H_
