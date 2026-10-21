// Report typing latency between queuing USB and screen brightness changing
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifdef PLATFORMIO
#define BOUNCE_LOCK_OUT
#include <Arduino.h>
#include <Bounce2.h>

#include "config.h"
#include "typing_latency_tester.h"

// Button states
auto button_main = Bounce2::Button();
auto button_second = Bounce2::Button();
auto button_third = Bounce2::Button();
// Dev tool's button, attached only when kAdcRawCapture builds the tool
auto button_adc_capture = Bounce2::Button();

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
  if constexpr (kAdcRawCapture) {
    button_adc_capture.attach(kButtonAdcCapturePin, INPUT_PULLUP);
    button_adc_capture.setPressedState(LOW);
    button_adc_capture.interval(30);
  }
}

void loop() {
  // Read buttons
  button_main.update();
  button_second.update();
  button_third.update();

  if (button_main.pressed()) {
    typing_latency_tester::ButtonMainPressed();
  }
  if (button_second.pressed()) {
    typing_latency_tester::ButtonSecondPressed();
  }
  if (button_third.pressed()) {
    typing_latency_tester::ButtonThirdPressed();
  }

  // Dev tool's button; an unattached Bounce2 button never reads pressed
  if constexpr (kAdcRawCapture) {
    button_adc_capture.update();
    if (button_adc_capture.pressed()) {
      typing_latency_tester::ButtonAdcCapturePressed();
    }
  }
}
#endif  // PLATFORMIO
