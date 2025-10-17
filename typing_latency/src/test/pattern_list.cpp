// Compile smoke test PatternList
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "../pattern/pattern_list.h"

#include <AUnit.h>

#include "../util/expected.h"

namespace typing_latency_tester {

void Foo() {
  PatternList list = PatternList();
  list.Setup();
}
}  // namespace typing_latency_tester
