// Report typing latency between queuing USB and screen brightness changing.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifdef PLATFORMIO
#include <Arduino.h>
#include <Bounce2.h>

#include "board/pins.h"
#include "typing_latency_tester.h"

using typing_latency_tester::kButtonDevPin;
using typing_latency_tester::kButtonMainPin;
using typing_latency_tester::kButtonSecondPin;
using typing_latency_tester::kButtonThirdPin;

namespace {

// User button states
auto button_main = Bounce2::Button();
auto button_second = Bounce2::Button();
auto button_third = Bounce2::Button();

// Dev button, runs whichever dev tool is built
auto button_dev = Bounce2::Button();

}  // namespace

void setup() {
  typing_latency_tester::Setup();

  // Buttons pull up
  button_main.attach(kButtonMainPin, INPUT_PULLUP);
  button_main.setPressedState(LOW);
  button_main.interval(30);
  button_second.attach(kButtonSecondPin, INPUT_PULLUP);
  button_second.setPressedState(LOW);
  button_second.interval(30);
  button_third.attach(kButtonThirdPin, INPUT_PULLUP);
  button_third.setPressedState(LOW);
  button_third.interval(30);
  button_dev.attach(kButtonDevPin, INPUT_PULLUP);
  button_dev.setPressedState(LOW);
  button_dev.interval(30);
}

void loop() {
  // Read buttons
  button_main.update();
  button_second.update();
  button_third.update();
  button_dev.update();

  if (button_main.pressed()) {
    typing_latency_tester::ButtonMainPressed();
  }
  if (button_second.pressed()) {
    typing_latency_tester::ButtonSecondPressed();
  }
  if (button_third.pressed()) {
    typing_latency_tester::ButtonThirdPressed();
  }
  if (button_dev.pressed()) {
    typing_latency_tester::ButtonDevPressed();
  }
}
#endif  // PLATFORMIO
