// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "rgb_led.h"

#include "../config.h"  // IWYU pragma: keep, used for PIN_NEOPIXEL

// Cores beyond Adafruit support a NeoPixel or compatible,
// so enable it generally.
#if defined(HAVE_NEOPIXEL)
#include <Adafruit_NeoPixel.h>
#endif

namespace typing_latency_tester {
namespace rgb_led {

namespace {
// RGB LED (a strand with 1 pixel)
#if defined(HAVE_NEOPIXEL)
Adafruit_NeoPixel pixels(1, PIN_NEOPIXEL);
#endif
}  // namespace

void Setup(uint32_t color) {
#if defined(HAVE_NEOPIXEL)
  pixels.begin();  // initialize the pixel
  Color(color);
#else
  (void)color;
#endif
}

void Color(uint32_t color) {
#if defined(HAVE_NEOPIXEL)
  pixels.setPixelColor(0, color);
  pixels.show();
#else
  (void)color;
#endif
}
}  // namespace rgb_led
}  // namespace typing_latency_tester
