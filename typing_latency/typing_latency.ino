// Report typing latency between queuing USB and screen brightness changing
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT


#define BOUNCE_LOCK_OUT
#include <Bounce2.h>  // Debounce library for button input
#include <Keyboard.h>  // Arduino HID lib with Keyboard
#include <ArduinoLog.h>  // Nicer logging to Serial
#include <AUnit.h>  // Unit testing, particularly for typed patterns

#include "src/typing_latency_tester.h"

// Board specifics: Begin
// QT Py M0
const auto kSensorPin = A3;  // A0 to A10, except 4 and 5, matching GPIO #'s
const auto kButtonMainPin = 7;  // by the corner
const auto kButtonSecondPin = 9;  // more tucked in, so secondary
// Board specifics: End

// State
auto button_main = Bounce2::Button();
auto button_second = Bounce2::Button();

// Worker code facade
auto tester = typing_latency_tester::TypingLatencyTester(kSensorPin);


void setup() {
  // Button: pull up
  button_main.attach(kButtonMainPin, INPUT_PULLUP);
  button_main.setPressedState(LOW);
  button_main.interval(30);
  button_second.attach(kButtonSecondPin, INPUT_PULLUP);
  button_second.setPressedState(LOW);
  button_second.interval(30);

  // Serial and Keyboard init
  Serial.begin(9600);  // Latency and debug logging. Over USB, typically.
  Keyboard.begin();  // Keyboard device for typing latency. Over USB
  // Wait for serial to be up and have send us initial data.
  while(!Serial && !Serial.available()){}

  randomSeed(analogRead(0));

  // Logger init
  Log.begin(LOG_LEVEL_VERBOSE, &Serial);
  Log.noticeln("===================================");
  Log.noticeln("=== Begin Typing Latency Tester ===");

  tester.setup();
}


void loop() {
  // Start unit tests, which remember they were started.
  aunit::TestRunner::run();

  // Read buttons
  button_main.update();
  button_second.update();

  if (button_main.pressed()) {
    tester.button_main_pressed();
  }
  if (button_second.pressed()) {
    tester.button_second_pressed();
  }
}
