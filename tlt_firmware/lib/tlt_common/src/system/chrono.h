/// Specializations of _ms and _us suffixes for uint32
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SYSTEM_CHRONO_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SYSTEM_CHRONO_H_

#include <chrono>

namespace typing_latency_tester {
namespace impl {

/// Milliseconds duration specialization of std::chrono::duration as int32
///
/// Matching Arduino milliseconds int32 instead of normal C++ int45
using Milliseconds = std::chrono::duration<uint32_t, std::milli>;

/// Microseconds duration specialization of std::chrono::duration as int32
///
/// Matching Arduino microseconds int32 instead of normal C++ int55
using Microseconds = std::chrono::duration<uint32_t, std::micro>;

}  // namespace impl

/// Suffix of _ms on literals to create Milliseconds: 22_ms
constexpr impl::Milliseconds operator""_ms(
    unsigned long long value) {  // NOLINT(runtime/int), has to be long long
  return impl::Milliseconds(static_cast<uint32_t>(value));
}

/// Suffix of _us on literals to create Microseconds: 12_us
constexpr impl::Microseconds operator""_us(
    unsigned long long value) {  // NOLINT(runtime/int), has to be long long
  return impl::Microseconds(static_cast<uint32_t>(value));
}

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SYSTEM_CHRONO_H_
