// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "error_out.h"

#include <Adafruit_USBD_CDC.h>

#include "board/board.h"
#include "board/keyboard.h"
#include "pal/rgb_led.h"

namespace typing_latency_tester {

namespace {
// Remember how often we've tried to die
auto entered_first_death = false;
auto entered_second_death = false;

// Blink red forever
[[noreturn]] void BlinkRed() {
  while (true) {
    // Blink LED red on/off
    rgb_led::Color(0x00500000u);
    board.delay(impl::Milliseconds(500));
    rgb_led::Color(0x00000000u);
    board.delay(impl::Milliseconds(500));
  }
}
}  // namespace

[[noreturn]] void error_fatal(const char* msg) {
  // Try to send messages about why dying, on first death
  if (!entered_first_death) {
    entered_first_death = true;
    // Set LED to red
    rgb_led::Color(0x00500000u);
    // Try serial message
    SerialTinyUSB.print("\nFATAL ERROR: ");
    SerialTinyUSB.print(msg);
    SerialTinyUSB.println(" Hanging.");
    // Try keyboard message
    keyboard.Type("\nFATAL ERROR: ");
    keyboard.Type(msg);
    keyboard.Type(" Hanging.");
    // Hang
    BlinkRed();
  }

  // On second death, just try to blink red
  if (!entered_second_death) {
    entered_second_death = true;
    BlinkRed();
  }

  // On third death, just hang
  while (true) {
    // hang
  }
}

}  // namespace typing_latency_tester
