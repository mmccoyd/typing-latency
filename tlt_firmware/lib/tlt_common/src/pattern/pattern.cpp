// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pattern.h"

namespace typing_latency_tester {

void Pattern::Type(const Keys& keys) const {
  // Type each key
  for (auto k : keys) {
    board_->Type(k);
  }
}

HidTimes Pattern::TypeTimed(const Keys& keys) const {
  // Save timestamps for the first key, type them all
  bool is_first = true;
  HidTimes ret_val;

  // Type each key
  for (auto k : keys) {
    HidTimes times = board_->Type(k);
    if (is_first) {
      ret_val = times;
      is_first = false;
    }
  }
  return ret_val;
}

}  // namespace typing_latency_tester
