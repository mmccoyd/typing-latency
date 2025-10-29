// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "typing_latency_tester.h"

#include "sampler.h"
#include "system/expected.h"
// #include "system/free_memory.h"
#include "system/hardware_metrics.h"
// #include "board/log.h"

namespace typing_latency_tester {

void TypingLatencyTester::Setup() {
  impl::RunHardwareMetrics(sensor_pin_);
  pattern_list_.Setup();
}

void TypingLatencyTester::ButtonSecondPressed() {
  // impl::FreeMemorySerialPrint();
  pattern_list_.Next();
}

void TypingLatencyTester::ButtonMainPressed() {
  // log.noticeln("-- Button main pressed start --");

  if (true) {
    auto pattern = pattern_list_.Current();
    if (pattern) {
      Sampler sampler = Sampler(*pattern, sensor_pin_);
      log.noticeln("-- got sampler --");
      auto run_result = sampler.Run();
      if (run_result) {
        sampler.Process();
        sampler.Report();
      }
    }
  }
  // Log.noticeln("-- Button main pressed end --");
}

// Static instance of Logger connected to the serial device
// Logger Log(Serial);
}  // namespace typing_latency_tester
