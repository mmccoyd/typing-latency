// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "typing_latency_tester.h"

#include "board/log.h"
#include "report/report.h"
#include "sampler.h"
#include "system/hardware_metrics.h"

namespace typing_latency_tester {

void TypingLatencyTester::Setup() {
  impl::RunHardwareMetrics();
  pattern_list_.Setup();
}

void TypingLatencyTester::ButtonSecondPressed() { pattern_list_.Next(); }

void TypingLatencyTester::ButtonMainPressed() {
  log.traceln("-- Button main pressed start --");
  auto pattern = pattern_list_.Current();
  if (pattern) {
    Sampler sampler = Sampler(*pattern);
    auto run_result = sampler.Run();
    if (run_result) {
      report::UpdateCommon(sampler);
      report::SendTypedReport(sampler);
      report::SendSerialReport(sampler);
    }
  }
  log.traceln("-- Button main pressed end --");
}

// Static instance of Logger connected to the serial device
// Logger Log(Serial);
}  // namespace typing_latency_tester
