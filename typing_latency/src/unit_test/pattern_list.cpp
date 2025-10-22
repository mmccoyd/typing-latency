// Compile smoke test PatternList
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "unit_test.h"

#ifdef AUNIT_CAN_USE
#include <AUnit.h>

#include "../pattern/pattern_list.h"
// #include "../system/expected.h"

namespace typing_latency_tester {

void Foo() {
  PatternList list = PatternList();
  list.Setup();
}
}  // namespace typing_latency_tester
#endif  // AUNIT_CAN_USE
