// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "util.h"

namespace typing_latency_tester {

bool operator<(const MinMax& lhs, const MinMax& rhs) {
  if (lhs.min != rhs.min) {
    return lhs.min < rhs.min;
  }
  return lhs.max < rhs.max;
}

void MinMax::SerialShort() const {
  board.print("[");
  board.print(min);
  board.print(", ");
  board.print(max);
  board.print("]");
}

}  // namespace typing_latency_tester
