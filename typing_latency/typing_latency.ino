// Report typing latency between queuing USB and screen brightness changing
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#define BOUNCE_LOCK_OUT
#include <Bounce2.h>  // Debounce library for button input
#include <Keyboard.h>  // Arduino HID lib with Keyboard
#include <ArduinoLog.h>  // Nicer logging to Serial

#if  defined(ADAFRUIT_QTPY_M0)
#include <AUnit.h>  // Unit testing, particularly for typed patterns
#define AUNIT_CAN_USE
#endif

// Include NeoPixel on AdaFruit board cores that provide it
#if  defined(ADAFRUIT_QTPY_M0)
#include <Adafruit_NeoPixel.h>
#define ADAFRUIT_HAS_NEOPIXEL
#endif  // has include Adafruit_NeoPixel.h

#include "src/typing_latency_tester.h"
#include "config.h"

// RGB colors (as hex white, red, green, blue)
const auto RGB_START = 0x00100800U; // Orange as "running but not ready yet"
const auto RGB_SETUP_DONE = 0x00000300U; // Green

// Button states
auto button_main = Bounce2::Button();
auto button_second = Bounce2::Button();

// Worker code facade
auto tester = typing_latency_tester::TypingLatencyTester(kSensorPin);

// RGB LED (strand with 1 pixel)
#ifdef ADAFRUIT_HAS_NEOPIXEL
Adafruit_NeoPixel pixels(1, PIN_NEOPIXEL);
#endif  // ADAFRUIT_HAS_NEOPIXEL

void setup() {
  // RGB LED lit at start, as "on but working at startup"
  #ifdef ADAFRUIT_HAS_NEOPIXEL
  pixels.begin();  // initialize the pixel
  pixels.setPixelColor(0, RGB_START);
  pixels.show();
  #endif  // ADAFRUIT_HAS_NEOPIXEL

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
  auto start = millis();
  while(!Serial && !Serial.available()){
    auto now = millis();
    if (now - start > 1000) {
      break;
    }
    delay(100);
  }

  randomSeed(analogRead(0));

  // Logger init
  Log.begin(LOG_LEVEL_VERBOSE, &Serial);
  Log.noticeln("===================================");
  Log.noticeln("=== Begin Typing Latency Tester ===");

  tester.Setup();

  // RGB LED as "Setup done"
  #ifdef ADAFRUIT_HAS_NEOPIXEL
  delay(500);
  pixels.setPixelColor(0, RGB_SETUP_DONE);
  pixels.show();
  #endif // ADAFRUIT_HAS_NEOPIXEL
}


void loop() {
  #ifdef  AUNIT_CAN_USE
  // Start unit tests, which remember they were started.
  aunit::TestRunner::run();
  #endif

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
