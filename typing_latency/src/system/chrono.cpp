// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "chrono.h"

namespace typing_latency_tester {
// clang suppress: We want a suffix, and the only option is the old style
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-literal-operator"

impl::Milliseconds operator"" _ms(
    unsigned long long value) {  // NOLINT(runtime/int), has to be long long
  return impl::Milliseconds(static_cast<uint32_t>(value));
}

impl::Microseconds operator"" _us(
    unsigned long long value) {  // NOLINT(runtime/int), has to be long long
  return impl::Microseconds(static_cast<uint32_t>(value));
}

#pragma clang diagnostic pop
}  // namespace typing_latency_tester
