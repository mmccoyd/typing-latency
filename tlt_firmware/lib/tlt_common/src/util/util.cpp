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
  output.print("MinMax[");
  output.print(min);
  output.print(", ");
  output.print(max);
  output.print("]");
}

void MinMax::SerialShort(TltPrint& output) const {
  output.print("[");
  output.print(min);
  output.print(", ");
  output.print(max);
  output.print("]");
}

void MinMax::TypeShort(Board& board) const {
  board.Type("[");
  board.FormatAndType(min);
  board.Type(" ");
  board.FormatAndType(max);
  board.Type("]");
}

}  // namespace typing_latency_tester
