// Report typing latency between queuing USB and screen brightness changing
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#define BOUNCE_LOCK_OUT
#include <ArduinoLog.h>  // Nicer logging to Serial
#include <Bounce2.h>     // Debounce library for button input
#include <Keyboard.h>    // Arduino HID lib with Keyboard

#include "config.h"
#include "src/board/board.h"
#include "src/typing_latency_tester.h"
#include "src/unit_test/unit_test.h"

// Button states
auto button_main = Bounce2::Button();
auto button_second = Bounce2::Button();

// Board for RGB LED
auto& board = typing_latency_tester::board;
// Core latency tester
auto tester = typing_latency_tester::TypingLatencyTester();
// Unit tests to check pattern definitions
auto unit_tests = typing_latency_tester::UnitTests();

void setup() {
  board.setup();
  board.color_starting();

  // Buttons pull up
  button_main.attach(kButtonMainPin, INPUT_PULLUP);
  button_main.setPressedState(LOW);
  button_main.interval(30);
  button_second.attach(kButtonSecondPin, INPUT_PULLUP);
  button_second.setPressedState(LOW);
  button_second.interval(30);

  // Serial and Keyboard init
  Serial.begin(9600);  // Latency and debug logging. Over USB, typically.
  Keyboard.begin();    // Keyboard device for typing latency. Over USB
  // Wait for serial to be up and have send us initial data.
  auto start = millis();
  while (!Serial && !Serial.available()) {
    auto now = millis();
    if (now - start > 1000) {
      break;
    }
    delay(100);
  }

  randomSeed(analogRead(0));

  // Logger init
  Log.begin(LOG_LEVEL_NOTICE, &Serial);
  Log.noticeln("===================================");
  Log.noticeln("=== Begin Typing Latency Tester ===");

  tester.Setup();

  delay(500);
  board.color_ready();
}

void loop() {
  unit_tests.Run();

  // Read buttons
  button_main.update();
  button_second.update();

  if (button_main.pressed()) {
    tester.ButtonMainPressed();
  }
  if (button_second.pressed()) {
    tester.ButtonSecondPressed();
  }
}
