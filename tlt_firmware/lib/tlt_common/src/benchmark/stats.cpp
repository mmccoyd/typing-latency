// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "benchmark/stats.h"

#include <algorithm>

namespace typing_latency_tester::impl {

void Stats::Add(SpanUs us) {
  min = std::min(min, us);
  max = std::max(max, us);
  sum_us += us.count();
  ++count;
}

void Stats::Print(TltPrint& out) const {
  out.print(count > 0 ? min.count() : uint32_t{0});
  out.print(" ");
  out.print(Mean().count());
  out.print(" ");
  out.print(max.count());
}

}  // namespace typing_latency_tester::impl
