// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "chrono.h"

namespace typing_latency_tester {

impl::Milliseconds operator"" _ms(
    unsigned long long value) {  // NOLINT(runtime/int), has to be long long
  return impl::Milliseconds(static_cast<uint32_t>(value));
}

impl::Microseconds operator"" _us(
    unsigned long long value) {  // NOLINT(runtime/int), has to be long long
  return impl::Microseconds(static_cast<uint32_t>(value));
}

}  // namespace typing_latency_tester
