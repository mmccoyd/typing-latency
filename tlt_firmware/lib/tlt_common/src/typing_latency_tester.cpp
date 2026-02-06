// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "typing_latency_tester.h"

#include <Adafruit_USBD_CDC.h>
#include <ArduinoLog.h>
#include <SerialUART.h>

#include "board/board.h"
#include "board/keyboard.h"
#include "pal/sensor.h"
#include "pattern/pattern_list.h"
#include "report/report.h"
#include "sampler.h"
#include "system/chrono.h"
#include "system/hardware_metrics.h"

namespace typing_latency_tester {

namespace {
const SensorArduino light_sensor = SensorArduino(kSensorPin);
PatternList pattern_list = PatternList(keyboard);
}  // namespace

void Setup() {
  board.Setup();

  // Report hardware metrics over hardware serial port
  impl::RunHardwareMetrics(light_sensor, Serial1);

  board.delay(impl::Milliseconds(500));
}

void ButtonMainPressed() {
  Log.traceln("--Button main: start --");
  auto pattern = pattern_list.Current();
  if (pattern) {
    Sampler sampler = Sampler(light_sensor, *pattern);
    auto run_result = sampler.Run(SerialTinyUSB);
    if (run_result) {
      report::UpdateCommon(sampler);
      report::SendTypedReport(sampler);
      report::SendSerialReport(SerialTinyUSB, sampler);
    }
  }
  Log.traceln("-- Button main: end --");
}

void ButtonSecondPressed() {
  Log.traceln("-- Button second: start --");
  // Switch pattern
  pattern_list.Next();

  Log.traceln("-- Button second: end --");
}

}  // namespace typing_latency_tester
