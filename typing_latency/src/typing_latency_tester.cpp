// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "typing_latency_tester.h"

#include <ArduinoLog.h>

#include "pattern.h"
#include "sampler.h"

namespace typing_latency_tester {

void TypingLatencyTester::button_a_pressed() {
  Log.noticeln("-- Button A pressed start --");

  // Debug ms and sensor
  // sensorValue = analogRead(kSensorPin);
  // Serial.print(millis());
  // Serial.print("  ");
  // Serial.println(sensorValue);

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
    Sampler sampler = Sampler(
        // new PatternHash(),
        // new PatternHash3(),
        new PatternBlock(), sensor_pin_);

    sampler.Run();
  }
  Log.noticeln("-- Button A pressed end --");
}

void TypingLatencyTester::button_b_pressed() {
  Log.noticeln("-- Button B pressed --");
}

// Static instance of Logger connected to the serial device
// Logger Log(Serial);
}  // namespace typing_latency_tester
