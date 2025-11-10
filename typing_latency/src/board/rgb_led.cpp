// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "rgb_led.h"

// On Adafruit cores that provide it, include <Adafruit_NeoPixel.h>
#if defined(ADAFRUIT_QTPY_M0)
#include <Adafruit_NeoPixel.h>
#define ADAFRUIT_HAS_NEOPIXEL
#endif  // has include Adafruit_NeoPixel.h

namespace typing_latency_tester {
namespace rgb_led {

namespace {
// RGB LED (a strand with 1 pixel)
#ifdef ADAFRUIT_HAS_NEOPIXEL
Adafruit_NeoPixel pixels(1, PIN_NEOPIXEL);
#endif
}  // namespace

void Setup(uint32_t color) {
#ifdef ADAFRUIT_HAS_NEOPIXEL
  pixels.begin();  // initialize the pixel
  Color(color);
#endif
}

void Color(uint32_t color) {
#ifdef ADAFRUIT_HAS_NEOPIXEL
  pixels.setPixelColor(0, color);
  pixels.show();
#endif
}
}  // namespace rgb_led
}  // namespace typing_latency_tester
