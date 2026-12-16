// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "system/error_out.h"

#include <Adafruit_USBD_CDC.h>

#include "config.h"
#include "pal/rgb_led.h"

namespace typing_latency_tester {

namespace {
// Remember how often we've tried to die
constinit auto entered_first_death = false;
constinit auto entered_second_death = false;
}  // namespace

[[noreturn]] void error_fatal(const char* msg) {
  // Try to send messages about why dying, on first death
  if (!entered_first_death) {
    entered_first_death = true;
    // Set LED to red
    rgb_led::Color(kStatusColorFatalError);
    // Try serial message
    SerialTinyUSB.print("\nFATAL ERROR: ");
    SerialTinyUSB.print(msg);
    SerialTinyUSB.println(" Hanging.");
    // Hang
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
