// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "util.h"

namespace typing_latency_tester {

bool operator<(const MinMax& lhs, const MinMax& rhs) {
  if (lhs.min != rhs.min) {
    return lhs.min < rhs.min;
  }
  return lhs.max < rhs.max;
}

void MinMax::SerialPrint(TltPrint& output) const {
  output.print(R"({ "min": )");
  output.print(min.value());
  output.print(R"(, "max": )");
  output.print(max.value());
  output.print(R"( })");
}

void MinMax::TypeShort(Board& board) const {
  board.Type("[");
  board.FormatAndType(min.value());
  board.Type(" ");
  board.FormatAndType(max.value());
  board.Type("]");
}

}  // namespace typing_latency_tester
