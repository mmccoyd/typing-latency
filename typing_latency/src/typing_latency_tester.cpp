// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "typing_latency_tester.h"

#include "board/board.h"
#include "board/log.h"
#include "pattern/pattern_list.h"
#include "report/report.h"
#include "sampler.h"
#include "system/chrono.h"
#include "system/hardware_metrics.h"

namespace typing_latency_tester {

namespace {
PatternList pattern_list = PatternList();
}

void Setup() {
  board.Setup();
  board.color_starting();

  // Logger init
  log.noticeln("===================================");
  log.noticeln("=== Begin Typing Latency Tester ===");

  impl::RunHardwareMetrics();
  pattern_list.Setup();

  board.delay(impl::Milliseconds(500));
  board.color_ready();
}

void ButtonSecondPressed() { pattern_list.Next(); }

void ButtonMainPressed() {
  log.traceln("-- Button main pressed start --");
  auto pattern = pattern_list.Current();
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
