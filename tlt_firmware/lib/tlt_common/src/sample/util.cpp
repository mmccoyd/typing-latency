// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sample/util.h"

#include "sample/ms_window.h"

namespace typing_latency_tester {

bool operator<(const MinMax& lhs, const MinMax& rhs) {
  if (lhs.min != rhs.min) {
    return lhs.min < rhs.min;
  }
  return lhs.max < rhs.max;
}

MinMax MinMax::RoundedToCodes() const {
  // Round each edge as the prints do, then back to the subsamples' unit
  return {SubSampleFromCodes(CodesFromSubSample(min)),
          SubSampleFromCodes(CodesFromSubSample(max))};
}

// Both prints round to whole codes, the wire's and the user's unit

void MinMax::SerialPrint(TltPrint& output) const {
  output.print(R"({ "min": )");
  output.print(CodesFromSubSample(min).value());
  output.print(R"(, "max": )");
  output.print(CodesFromSubSample(max).value());
  output.print(R"( })");
}

void MinMax::TypeShort(Board& board) const {
  board.Type("[");
  board.FormatAndType(CodesFromSubSample(min).value());
  board.Type(" ");
  board.FormatAndType(CodesFromSubSample(max).value());
  board.Type("]");
}

}  // namespace typing_latency_tester
