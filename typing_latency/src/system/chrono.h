/// uint32 std::chrono::duration specializations for milli and micro seconds
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_SYSTEM_CHRONO_H_
#define TYPING_LATENCY_SRC_SYSTEM_CHRONO_H_

#include <chrono>

namespace typing_latency_tester {
namespace impl {

/// Milliseconds uint32_t std::chrono::duration specialization
// To match the storage Arduino returns and expects for milliseconds
using Milliseconds = std::chrono::duration<uint32_t, std::milli>;

/// Microseconds uint32_t std::chrono::duration specialization
// To match the storage Arduino returns and expects for microseconds
using Microseconds = std::chrono::duration<uint32_t, std::micro>;

}  // namespace impl

// clang suppress: We want a suffix, and the only option is the old style
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-literal-operator"
// cpplint: disable=runtime/int

/// Suffix of _ms on literals to create Milliseconds: 22_ms
impl::Milliseconds operator"" _ms(
    unsigned long long value);  // NOLINT(runtime/int), has to be long long

/// Suffix of _us on literals to create Microseconds: 12_us
impl::Microseconds operator"" _us(
    unsigned long long value);  // NOLINT(runtime/int), has to be long long

#pragma clang diagnostic pop

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_SYSTEM_CHRONO_H_
