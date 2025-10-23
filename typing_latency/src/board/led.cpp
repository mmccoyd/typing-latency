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

// RGB LED (strand with 1 pixel)
#ifdef ADAFRUIT_HAS_NEOPIXEL
Adafruit_NeoPixel pixels(1, PIN_NEOPIXEL);
#endif  // ADAFRUIT_HAS_NEOPIXEL

//

void Led::color_starting() {
#ifdef ADAFRUIT_HAS_NEOPIXEL
  pixels.begin();  // initialize the pixel
  pixels.setPixelColor(0, RGB_START);
  pixels.show();
#endif  // ADAFRUIT_HAS_NEOPIXEL
}

void Led::color_ready() {
#ifdef ADAFRUIT_HAS_NEOPIXEL
  pixels.setPixelColor(0, RGB_SETUP_DONE);
  pixels.show();
#endif  // ADAFRUIT_HAS_NEOPIXEL
}

}  // namespace impl

// Instance
impl::Led led;

}  // namespace typing_latency_tester
