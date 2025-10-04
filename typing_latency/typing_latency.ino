// Report latency for test typing to appear on screen
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

/*

Circuit:

- Pin A1 light sensor voltage in. Sensor wired from 3.3 to ground.
- Pin 12 Button to start test, pull down, pin to ground.
- Pin 13 LED built-in

- AdaFruit M0 Express should default to 1 kHz USB polling.
- Arduino Serial monitor seem 30 Hz. Or its time stamp is.

*/

#define BOUNCE_LOCK_OUT
#include <Bounce2.h>   // Debounce library with Button
#include <Keyboard.h>  // Arduino HID lib with Keyboard
#include <memory>

#include "src/typing_latency_tester.h"
#include "src/util/logger.h"

// === Begin: Adjust for new board ===

// Pins. Update these for your board and how you wired the sensor and buttons
// QT Py M0
const auto kSensorPin = A3;  // A0 to A10, except 4 and 5, matching GPIO #'s
const auto kButtonMainPin = 7;
// Trinket M0
// const auto kSensorPin = A3;  // A0 to A4, miss-matched with GPIO pin #'s
// const auto kButtonMainPin = 2;

// === End: Adjust for new board ===

// State
auto button = Bounce2::Button();

// Typing latency tester that sketch interacts with
auto tester = TypingLatencyTester(kSensorPin);


void setup() {
  // Button: pull up
  button.attach(kButtonMainPin, INPUT_PULLUP);
  button.setPressedState(LOW);
  button.interval(30);

  // Serial and Keyboard
  Log.begin(Serial);
  Keyboard.begin();
}


void loop() {
  // Read button
  button.update();

  if (button.pressed()) {  // isPressed(): down now, pressed(): was pressed.
    tester.button_a_pressed();
  }
}
