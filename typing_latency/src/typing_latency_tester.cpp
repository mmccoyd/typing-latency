// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "typing_latency_tester.h"

#include "board/board.h"
#include "board/log.h"
#include "pattern/pattern_list.h"
#include "report/report.h"
#include "sampler.h"
#include "system/chrono.h"
// #include "system/free_memory.h"
#include "system/hardware_metrics.h"

namespace typing_latency_tester {

namespace {
PatternList pattern_list = PatternList();
}

void Setup() {
  board.Setup();

  impl::RunHardwareMetrics();
  pattern_list.Setup();

  board.delay(impl::Milliseconds(500));
}

void ButtonMainPressed() {
  log::traceln("-- Button main: start --");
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
  log::traceln("-- Button main: end --");
}

void ButtonSecondPressed() {
  log::traceln("-- Button second: start --");

  // Benchmark the USB HID queuing times, as we are typing anyway.
  // Should move to internal to Type string, with an argument flag
  // impl::FreeMemorySerialPrint();  // Shows 25k free
  board.print("HID queuing times: ");
  board.type_metrics_report();  // BUG: Runs fine here, but ...

  // Switch pattern
  // impl::FreeMemorySerialPrint();
  pattern_list.Next();

  // impl::FreeMemorySerialPrint();
  // board.type_metrics_report();  // BUG: SAMD21 hangs, RP2040 fine

  // impl::FreeMemorySerialPrint();  // Shows 25k free
  log::traceln("-- Button second: end --");
}

}  // namespace typing_latency_tester
