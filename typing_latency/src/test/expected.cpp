// Testing/smoke test for our very thin std::expected clone
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "../util/expected.h"

our::expected<float, bool> divide(float a, float b) {
  if (b == 0) {
    return our::unexpected<bool>(false);
  }
  return (a / b);
}

bool use() {
  auto res = divide(3, 5);
  if (res) {
    return true;
  } else {
    return false;
  }
}
