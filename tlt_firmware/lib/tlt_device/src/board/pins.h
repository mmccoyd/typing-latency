// Define each board's name and the pins used for sensor, buttons, and LED.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_BOARD_PINS_H_
#define TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_BOARD_PINS_H_

#include <cstdint>

// spellchecker:ignore SPARKFUN

// Any `#include` a board section needs goes above, outside the namespace

namespace typing_latency_tester {

// ================================
// === Board pin configuration  ===
// ================================

// Adjust the pin definitions for the board you use and how you wired it.
//
// If you add a new board, add a new ARDUINO_XXX section
// with the appropriate board pins and specifics.
//
// For PlatformIO builds, platform.ini sets the board and ARDUINO_XXX.
//
// Every section sets the board name, the sensor pin, and four button pins.
// A section for a board with a status LED also says which kind.

/// Alias for pin numbers, wide enough for the RP2350's 48 GPIO pins.
using Pin = uint8_t;

// Default board, with provided firmware
#ifdef ARDUINO_PIMORONI_TINY2350
constexpr auto kBoardName = "Pimoroni Tiny 2350";
constexpr Pin kSensorPin = 28;  // Analog input A2 is GPIO pin 28
constexpr Pin kButtonMainPin = 4;
constexpr Pin kButtonSecondPin = 6;
constexpr Pin kButtonThirdPin = 27;  // A1 is GPIO pin 27
constexpr Pin kButtonDevPin = 29;    // A3, row 4 on left for a top left button
// RGB LED, active low: the pin sinks the current
#define HAVE_RGB_LED_PINS
constexpr Pin kLedRedPin = 18;
constexpr Pin kLedGreenPin = 19;
constexpr Pin kLedBluePin = 20;
#endif

// === User custom board (my_foo_board)
//
// Custom board code constants
//
// ifdef guarded by an earlephilhower define matching
// the specific board desired.
//
// Edit for your board details and pin use.
//
// Pairs with an environment to build from in
// `tlt_firmware/platformio.ini`
//
// For more details, see
// typing-latency.ReadTheDocs.io | Build | Adapting to other boards
//
#ifdef ARDUINO_SOME_SUPPORTED_BOARD_BUT_FIND_WHAT_IS_NEEDED
constexpr auto kBoardName = "My custom board modeled on Pimoroni Tiny 2350";
constexpr Pin kSensorPin = 28;  // Analog input A2 is GPIO pin 28
constexpr Pin kButtonMainPin = 4;
constexpr Pin kButtonSecondPin = 6;
constexpr Pin kButtonThirdPin = 27;  // A1 is GPIO pin 27
constexpr Pin kButtonDevPin = 29;    // A3, row 4 on left for a top left button
#endif

// Remaining boards with provided firmware

#ifdef ARDUINO_PIMORONI_TINY2040
constexpr auto kBoardName = "Pimoroni Tiny 2040";
constexpr Pin kSensorPin = 28;  // Analog input A2 is GPIO pin 28
constexpr Pin kButtonMainPin = 4;
constexpr Pin kButtonSecondPin = 6;
constexpr Pin kButtonThirdPin = 27;  // A1 is GPIO pin 27
constexpr Pin kButtonDevPin = 29;    // A3, row 4 on left for a top left button
// RGB LED, active low: the pin sinks the current
#define HAVE_RGB_LED_PINS
constexpr Pin kLedRedPin = 18;
constexpr Pin kLedGreenPin = 19;
constexpr Pin kLedBluePin = 20;
#endif

#ifdef ARDUINO_ADAFRUIT_QTPY_RP2040
constexpr auto kBoardName = "Adafruit QT Py RP2040";
constexpr Pin kSensorPin = 27;       // Labeled A2, chip pin 27
constexpr Pin kButtonMainPin = 4;    // Labeled MI, chip pin 4
constexpr Pin kButtonSecondPin = 6;  // Labeled SCK, chip pin 6
constexpr Pin kButtonThirdPin = 3;   // Labeled MO, chip pin 3
// Labeled SDA, chip pin 24, third from bottom left
constexpr Pin kButtonDevPin = 24;
#define HAVE_NEOPIXEL
#endif

#ifdef ARDUINO_SPARKFUN_PROMICRO_RP2040
constexpr auto kBoardName = "SparkFun Pro Micro RP2040";
constexpr Pin kSensorPin = 26;       // "A0"
constexpr Pin kButtonMainPin = 9;    // for button by the corner
constexpr Pin kButtonSecondPin = 7;  // for button more tucked in, so secondary
constexpr Pin kButtonThirdPin = 3;   // for button alongside the right board
constexpr Pin kButtonDevPin = 5;     // for button just below board
#define HAVE_NEOPIXEL
#endif

#ifdef ARDUINO_RASPBERRY_PI_PICO_2
constexpr auto kBoardName = "Raspberry Pi Pico 2";
constexpr Pin kSensorPin = 27;       // "A1"
constexpr Pin kButtonMainPin = 15;   // row 20 on left at very bottom
constexpr Pin kButtonSecondPin = 8;  // row 11 on left near middle
constexpr Pin kButtonThirdPin = 4;   // row  6 on left near top
constexpr Pin kButtonDevPin = 19;    // row 16 on right near bottom
#endif                               // ARDUINO_RASPBERRY_PI_PICO_2

#ifdef ARDUINO_SEEED_XIAO_RP2040
constexpr auto kBoardName = "Seeed Studio XIAO RP2040";
constexpr Pin kSensorPin = 28;       // A2 is chip pin GPIO 28
constexpr Pin kButtonMainPin = 4;    // D9 is chip pin GPIO 4
constexpr Pin kButtonSecondPin = 2;  // D8 is chip pin GPIO 2
constexpr Pin kButtonThirdPin = 3;   // D10 is chip pin GPIO 3
constexpr Pin kButtonDevPin = 6;     // D4 is chip pin GPIO 6
#define HAVE_NEOPIXEL
#endif  // ARDUINO_SEEED_XIAO_RP2040

#ifdef ARDUINO_SEEED_XIAO_RP2350
constexpr auto kBoardName = "Seeed Studio XIAO RP2350";
constexpr Pin kSensorPin = 28;       // A2 is chip pin 28
constexpr Pin kButtonMainPin = 4;    // D9 is chip pin 4
constexpr Pin kButtonSecondPin = 2;  // D8 is chip pin 2
constexpr Pin kButtonThirdPin = 3;   // D10 is chip pin 3
constexpr Pin kButtonDevPin = 6;     // D4 is chip pin GPIO 6
#define HAVE_NEOPIXEL
// The core's variant omits the WS2812 pins, so supply Seeed's wiki values
#ifndef PIN_NEOPIXEL
#define PIN_NEOPIXEL (22u)
#endif
#ifndef NEOPIXEL_POWER
#define NEOPIXEL_POWER (23u)
#endif
#endif  // ARDUINO_SEEED_XIAO_RP2350

// Verify the dev button has a pin to itself.
//
// A build for a board with no section above also stops here,
// with `kButtonDevPin` "not declared":
// add a section for the board, as the user custom board section describes.
static_assert(kButtonDevPin != kSensorPin && kButtonDevPin != kButtonMainPin &&
                  kButtonDevPin != kButtonSecondPin &&
                  kButtonDevPin != kButtonThirdPin,
              "kButtonDevPin must be a pin the board doesn't use.");

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_BOARD_PINS_H_
