// Testing/smoke test for our very thin std::expected clone
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "../system/expected.h"

namespace typing_latency_tester {
our::expected<float, bool> Divide(float a, float b) {
  if (b == 0) {
    return our::unexpected<bool>(false);
  }
  return (a / b);
}

bool Use() {
  auto res = Divide(3, 5);
  if (res) {
    return true;
  } else {
    return false;
  }
}

}  // namespace typing_latency_tester
