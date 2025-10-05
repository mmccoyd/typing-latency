// Smoke test use of tl::expected
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "../tl/expected.hpp"

// test expected
tl::expected<int, bool> foo(bool good) {
  if (good) {
    return 3;
  } else {
    return tl::unexpected<bool>(false);
  }
}
