// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "typing_latency_tester.h"

#include "util/logger.h"

TypingLatencyTester::TypingLatencyTester() {}

void TypingLatencyTester::button_a_pressed() {
  Log.Log("-- Button A pressed --");
}

void TypingLatencyTester::button_b_pressed() {
  Log.Log("-- Button B pressed --");
}

// Static instance of Logger connected to the serial device
// Logger Log(Serial);
