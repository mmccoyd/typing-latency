// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "system/error_out.h"

#include <Adafruit_USBD_CDC.h>
#include <ArduinoLog.h>

#include "config.h"
#include "pal/rgb_led.h"

namespace typing_latency_tester {

namespace {
// Remember how often we've tried to die
constinit auto entered_first_death = false;
constinit auto entered_second_death = false;
}  // namespace

[[noreturn]] void ErrorFatal(const char* msg) {
  // Try to send messages about why dying, on first death
  if (!entered_first_death) {
    entered_first_death = true;
    // Set LED to red, first as it needs neither serial port
    rgb_led::Color(kStatusColorFatalError);
    // Try debug UART message, which needs no USB host
    Log.fatalln("FATAL ERROR: %s Hanging.", msg);

    // Try USB serial message, last as it's the likeliest to fail
    SerialTinyUSB.println("{");

    SerialTinyUSB.println(R"(    "type": "fatal_error",)");

    SerialTinyUSB.print(R"(    "message": ")");
    SerialTinyUSB.print(msg);
    SerialTinyUSB.println(R"(")");

    SerialTinyUSB.println("}");
  }

  // On second death, just try to show red
  if (!entered_second_death) {
    entered_second_death = true;
    rgb_led::Color(kStatusColorFatalError);
  }

  // On third death, just hang
  while (true) {
    // hang
  }
}

}  // namespace typing_latency_tester
