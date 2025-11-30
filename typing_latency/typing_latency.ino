// Report typing latency between queuing USB and screen brightness changing
//
// This is the main file when using Arduino IDE.
// For PlatformIO, the main file is src/main.cpp.
// They should be nearly identical.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef PLATFORMIO
#define BOUNCE_LOCK_OUT
#include <Arduino.h>
#include <Bounce2.h>     // Debounce library for button input

#include "src/config.h"
#include "src/typing_latency_tester.h"

// Button states
auto button_main = Bounce2::Button();
auto button_second = Bounce2::Button();

void setup() {
  typing_latency_tester::Setup();

  // Buttons pull up
  button_main.attach(kButtonMainPin, INPUT_PULLUP);
  button_main.setPressedState(LOW);
  button_main.interval(30);
  button_second.attach(kButtonSecondPin, INPUT_PULLUP);
  button_second.setPressedState(LOW);
  button_second.interval(30);
}

void loop() {
  // Serial: Not all cores have built in support
  #ifdef TINYUSB_NEED_POLLING_TASK
  // Manual call tud_task since it isn't called by Core's background
  TinyUSBDevice.task();
  #endif

  // Read buttons
  button_main.update();
  button_second.update();

  if (button_main.pressed()) {
    typing_latency_tester::ButtonMainPressed();
  }
  if (button_second.pressed()) {
    typing_latency_tester::ButtonSecondPressed();
  }
}
#endif  // Not PLATFORMIO
