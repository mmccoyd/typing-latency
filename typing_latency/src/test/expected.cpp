// Smoke test use of tl::expected
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "../tl/expected.hpp"

namespace typing_latency_tester {

// test expected
tl::expected<int, bool> foo(bool good) {
  if (good) {
    return 3;
  } else {
    return tl::unexpected<bool>(false);
  }
}
}  // namespace typing_latency_tester
