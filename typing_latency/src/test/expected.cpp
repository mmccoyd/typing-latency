// Compile smoke tests of tl::expected
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "../tl/expected.hpp"

#include <Arduino.h>  // String

#include <cstring>  // strlen()

namespace typing_latency_tester {

// Fake input to avoid "always true" warnings
auto fake_input = true;

// Using bool as error "content"
tl::expected<int, bool> InnerBool(bool good) {
  if (good) {
    return 3;
  } else {
    return tl::unexpected<bool>(false);
  }
}

// Using const char*
tl::expected<int, const char*> InnerCharStar(bool good) {
  if (good) {
    return 3;
  } else {
    return tl::unexpected<const char*>("bad this way");
  }
}
int CallInnerCharStar() {
  auto res = InnerCharStar(fake_input);
  if (res) {
    return *res;
  } else {
    // Do something about the error
    auto bar = res.error();
    return strlen(bar);
  }
}

// Using String
tl::expected<int, String> InnerStr(bool good) {
  if (good) {
    return 3;
  } else {
    return tl::unexpected<String>(String("bad this way"));
  }
}
int CallInnerStr() {
  auto res = InnerStr(fake_input);
  if (res) {
    return *res;
  } else {
    // Do something about the error
    auto bar = res.error();
    return bar.length();
  }
}

}  // namespace typing_latency_tester
