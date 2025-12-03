// Dummy main for native build
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board/log.h"
#include "board/sensor.h"
#include "system/error_out.h"

int main(int argc, char** argv) {
  (void)argc;
  (void)argv;

  SensorArduino sensor(5);
  auto brightness = sensor.Read();
  (void)brightness;

  typing_latency_tester::log::trace("get_time() returned foo");
  return 0;
}
