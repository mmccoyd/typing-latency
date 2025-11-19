// Define the pins used for sensor and buttons
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_CONFIG_H_
#define TYPING_LATENCY_SRC_CONFIG_H_

// Only one board configurations should be uncommented below.
// Adjust the pin definitions for the board you use and how you wired it.

// RGB LED: PIN_NEOPIXEL is defined by both the
// Adafruit QT Py and Sparkfun ProMicro RP2040 cores,
// so colored LED status should work on both.

// ===
// Adafruit QT Py M0
constexpr auto kSensorPin = 3;        // A0 to A10, except 4 and 5, like GPIO
constexpr auto kButtonMainPin = 7;    // by the corner
constexpr auto kButtonSecondPin = 9;  // more tucked in, so secondary
#define HAVE_NEOPIXEL

// ===
// Sparkfun Pro Micro RP2040
// constexpr auto kSensorPin = 26;       // "A0"
// constexpr auto kButtonMainPin = 9;    // by the corner
// constexpr auto kButtonSecondPin = 7;  // more tucked in, so secondary
// #define HAVE_NEOPIXEL

// ===
// Pico 2W RP2350
// constexpr auto kSensorPin = 27;        // "A1"
// constexpr auto kButtonMainPin = 14;    // by the corner
// constexpr auto kButtonSecondPin = 12;  // more tucked in, so secondary

// ====================================
// === System parameters below here ===
// ====================================
// Usually these don't need to be changed to adapt to a new board.

/// Samples that need to be in final brightness range (or past it)
/// to consider that the AB transition was complete
/// at the start of that sequence.
/// So if this is 4, and the samples are AAAAA..BB..BBBB..,
/// then the transition is complete at the third B.
/// Samples are 1 ms apart.
constexpr auto kSamplesNeedToSatisfy = 10;
/// Extra Samples to take past those needed to check for final.
/// This gives a bit longer view of whether the brightness has settled.
constexpr auto kSamplesExtra = 10;

/// USB HID boot protocol
/// The boot protocol is for keyboard use, and thus latency testing,
/// on simple host software, such as the BIOS or the boot loader.
/// Past the boot stage, keyboards normally use the better report protocol.
constexpr auto kUseUsbBootProtocal = false;

#endif  // TYPING_LATENCY_SRC_CONFIG_H_
