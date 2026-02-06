// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "util.h"

#include "board/keyboard.h"

namespace typing_latency_tester {

bool operator<(const MinMax& lhs, const MinMax& rhs) {
  if (lhs.min != rhs.min) {
    return lhs.min < rhs.min;
  }
  return lhs.max < rhs.max;
}

void MinMax::SerialPrint(Print& output) const {
  output.print("MinMax[");
  output.print(min);
  output.print(", ");
  output.print(max);
  output.print("]");
}

void MinMax::SerialShort(Print& output) const {
  output.print("[");
  output.print(min);
  output.print(", ");
  output.print(max);
  output.print("]");
}

void MinMax::TypeShort() const {
  keyboard.Type("[");
  keyboard.FormatAndType(min);
  keyboard.Type(" ");
  keyboard.FormatAndType(max);
  keyboard.Type("]");
}

}  // namespace typing_latency_tester
