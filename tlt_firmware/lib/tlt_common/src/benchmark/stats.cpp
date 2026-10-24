// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "benchmark/stats.h"

#include <algorithm>

namespace typing_latency_tester::impl {

void Stats::Add(Microseconds us) {
  const auto v = static_cast<uint32_t>(us.count());
  min = std::min(min, v);
  max = std::max(max, v);
  sum += v;
  ++count;
}

void Stats::Print(TltPrint& out) const {
  out.print(count > 0 ? min : uint32_t{0});
  out.print(" ");
  out.print(Mean());
  out.print(" ");
  out.print(max);
}

}  // namespace typing_latency_tester::impl
