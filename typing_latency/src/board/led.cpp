// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "led.h"

// Include <Adafruit_NeoPixel.h> on AdaFruit cores that provide it
#if defined(ADAFRUIT_QTPY_M0)
#include <Adafruit_NeoPixel.h>
#define ADAFRUIT_HAS_NEOPIXEL
#endif  // has include Adafruit_NeoPixel.h

namespace typing_latency_tester {
namespace impl {

// Our RGB LED (strand with 1 pixel)
#ifdef ADAFRUIT_HAS_NEOPIXEL
Adafruit_NeoPixel pixels(1, PIN_NEOPIXEL);
#endif

bool Led::begin() {
#ifdef ADAFRUIT_HAS_NEOPIXEL
  return pixels.begin();  // initialize the pixel
#endif
  return true;
}

void Led::Color(uint32_t color) {
#ifdef ADAFRUIT_HAS_NEOPIXEL
  pixels.setPixelColor(0, color);
  pixels.show();
#endif
}

}  // namespace impl

// Instance
impl::Led led;

}  // namespace typing_latency_tester
