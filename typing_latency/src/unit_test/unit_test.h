// Unit test setup and access
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_UNIT_TEST_UNIT_TEST_H_
#define TYPING_LATENCY_SRC_UNIT_TEST_UNIT_TEST_H_

// If board is not an AVR
#if defined(ADAFRUIT_QTPY_M0)
#include <AUnit.h>  // Unit testing, particularly for typed patterns
#define AUNIT_CAN_USE
#endif

namespace typing_latency_tester {

class UnitTests {
 public:
  /// Start unit tests, which remember they were started.
  void Run() {
#ifdef AUNIT_CAN_USE
    aunit::TestRunner::run();
#endif
  }
};  // class

extern UnitTests unit_tests;

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_UNIT_TEST_UNIT_TEST_H_
