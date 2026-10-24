/// Wrap optional RGB LED, NeoPixel or three PWM pins, and its conditional
/// includes
//
// In separate files just to remove the conditional
// compilation clutter from the main board file.
//
// On native platform does nothing.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_RGB_LED_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_RGB_LED_H_

#include <cstdint>

/// Wrap optional RGB LED. Used to show startup state and any fatal error.
//
// It isn't injected as a dependency as doing that with system/error_out
// would be awkward, and it isn't an involved component nor needed to
// provide feedback in other tests.
//
// Instead, for testing it is backed by real and fake versions of
// `Adafruit_NeoPixel.h`. With the fake one doing some mock tests.
// Boards with a discrete RGB LED drive its pins with PWM instead.
namespace typing_latency_tester::rgb_led {

/// Init the pixel
void Setup(uint32_t color = 0x00'00'00'00u);

/// Color as WRGB color. Such as with 0x00'ff'00'99u
void Color(uint32_t color);

}  // namespace typing_latency_tester::rgb_led

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_RGB_LED_H_
