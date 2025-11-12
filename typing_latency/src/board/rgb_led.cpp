// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "rgb_led.h"

// Cores beyond Adafruit support a NeoPixel or compatible,
// so enable it generally.
#include <Adafruit_NeoPixel.h>
#define HAVE_NEOPIXEL

namespace typing_latency_tester {
namespace rgb_led {

namespace {
// RGB LED (a strand with 1 pixel)
#ifdef HAVE_NEOPIXEL
Adafruit_NeoPixel pixels(1, PIN_NEOPIXEL);
#endif
}  // namespace

void Setup(uint32_t color) {
#ifdef HAVE_NEOPIXEL
  pixels.begin();  // initialize the pixel
  Color(color);
#endif
}

void Color(uint32_t color) {
#ifdef HAVE_NEOPIXEL
  pixels.setPixelColor(0, color);
  pixels.show();
#endif
}
}  // namespace rgb_led
}  // namespace typing_latency_tester
