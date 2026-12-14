// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pal/rgb_led.h"

#include "board/pins.h"  // IWYU pragma: keep, PIN_NEOPIXEL or the LED pins

// One backend per board's LED: each block is the whole implementation

#if defined(HAVE_NEOPIXEL)
// ===================
// === NeoPixel: cores beyond Adafruit support a NeoPixel or compatible,
// so enable it generally.
#include <Adafruit_NeoPixel.h>
#include <Arduino.h>

namespace typing_latency_tester::rgb_led {

namespace {
// RGB LED (a strand with 1 pixel)
Adafruit_NeoPixel pixels(1, PIN_NEOPIXEL);
}  // namespace

void Setup(uint32_t color) {
#if defined(NEOPIXEL_POWER)
  // Some boards gate the pixel's supply;
  // the core names the pin but leaves it off
  ::pinMode(NEOPIXEL_POWER, OUTPUT);
  ::digitalWrite(NEOPIXEL_POWER, HIGH);
#endif
  pixels.begin();  // initialize the pixel
  Color(color);
}

void Color(uint32_t color) {
  pixels.setPixelColor(0, color);
  pixels.show();
}

}  // namespace typing_latency_tester::rgb_led

#elif defined(HAVE_RGB_LED_PINS)
// ====================
// === Discrete RGB LED: three active-low pins driven by PWM
#include <Arduino.h>

namespace typing_latency_tester::rgb_led {

namespace {
/// Full scale of analogWrite(), the core's default range.
constexpr uint32_t kPwmMax = 255;

/// Drives one LED element at `level` of 0-255, through its sinking pin.
void Element(Pin pin, uint32_t level) {
  // Active low: the time the pin is low is the time the element is lit
  ::analogWrite(pin, static_cast<int>(kPwmMax - (level & 0xffu)));
}
}  // namespace

void Setup(uint32_t color) {
  // analogWrite() claims each pin for PWM on its first call
  Color(color);
}

void Color(uint32_t color) {
  // Unpack 0xWWRRGGBB; there's no white element, so W is dropped
  Element(kLedRedPin, color >> 16);
  Element(kLedGreenPin, color >> 8);
  Element(kLedBluePin, color);
}

}  // namespace typing_latency_tester::rgb_led

#else
// ===================
// === No LED on this board: calls do nothing

namespace typing_latency_tester::rgb_led {

void Setup(uint32_t color) { (void)color; }

void Color(uint32_t color) { (void)color; }

}  // namespace typing_latency_tester::rgb_led

#endif
