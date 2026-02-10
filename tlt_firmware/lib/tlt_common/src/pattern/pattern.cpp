// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pattern.h"

namespace typing_latency_tester {

void Pattern::Type(const Keys& keys) const {
  // Type each key on the board
  for (auto k : keys) {
    board_->Type(k);
  }
}

}  // namespace typing_latency_tester
