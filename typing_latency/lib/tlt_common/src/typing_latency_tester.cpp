// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "typing_latency_tester.h"

#include "board/board.h"
#include "board/log.h"
#include "pattern/pattern_list.h"
#include "report/report.h"
#include "sampler.h"
#include "system/chrono.h"
// #include "system/free_memory.h"
#include "board/sensor.h"
#include "system/hardware_metrics.h"

namespace typing_latency_tester {

namespace {
const SensorArduino light_sensor = SensorArduino(kSensorPin);
PatternList pattern_list = PatternList();
}  // namespace

void Setup() {
  board.Setup();

  // Disabled as Serial listener can catch just the last lines
  // impl::RunHardwareMetrics(light_sensor);

  pattern_list.Setup();

  board.delay(impl::Milliseconds(500));
}

void ButtonMainPressed() {
  log::traceln("-- Button main: start --");
  auto pattern = pattern_list.Current();
  if (pattern) {
    Sampler sampler = Sampler(light_sensor, *pattern);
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

  // Switch pattern
  pattern_list.Next();

  log::traceln("-- Button second: end --");
}

}  // namespace typing_latency_tester
