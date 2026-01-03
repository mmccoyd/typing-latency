// Top level latency tester functions. Accessed by the Arduino .ino file.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_TYPING_LATENCY_TESTER_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_TYPING_LATENCY_TESTER_H_

// Orchestrates the whole process when requested by the .ino file.
// Use: At global scope in sketch .ino
namespace typing_latency_tester {

// Setup, hardware report, logging errors
void Setup();

// Run test
void ButtonMainPressed();

// Select next pattern
void ButtonSecondPressed();

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_TYPING_LATENCY_TESTER_H_
