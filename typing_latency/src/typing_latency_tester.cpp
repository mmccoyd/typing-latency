// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "typing_latency_tester.h"

// #include <ArduinoLog.h>

#include <array>

#include "pattern/pattern.h"
#include "sampler.h"
#include "system/expected.h"
#include "system/hardware_metrics.h"

namespace typing_latency_tester {

void TypingLatencyTester::Setup() {
  impl::RunHardwareMetrics(sensor_pin_);
  pattern_list_.Setup();
}

void TypingLatencyTester::ButtonMainPressed() {
  // Log.noticeln("-- Button main pressed start --");

  // Debug ms and sensor
  // sensorValue = board.analogRead(kSensorPin);
  // board.print(millis());
  // board.print("  ");
  // board.println(sensorValue);

  // if (cnt == 0) {
  //   pat.PreClear();
  // }
  // if (cnt == 1) {
  //   pat.Write();
  // }
  // if (cnt == 2) {
  //   pat.Clear();
  // }
  // ++cnt;
  // cnt %= 3;

  if (true) {
    auto pattern = pattern_list_.Current();
    if (pattern) {
      Sampler sampler = Sampler(*pattern, sensor_pin_);
      if (sampler.Run()) {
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
