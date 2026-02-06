// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pattern.h"

namespace typing_latency_tester {

void Pattern::Type(const Keys& keys) const {
  // Type each key to the keyboard
  for (auto k : keys) {
    keyboard_->Type(k);
  }
}

}  // namespace typing_latency_tester
