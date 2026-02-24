// Fake NeoPixel lib so our code can run on native.
//
// Mirroring part of the interface from:
// [GitHub](https://github.com/adafruit/Adafruit_NeoPixel)
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_NATIVE_ARDUINO_SRC_ADAFRUIT_NEOPIXEL_H_
#define TLT_FIRMWARE_LIB_TLT_NATIVE_ARDUINO_SRC_ADAFRUIT_NEOPIXEL_H_

#include <cstdint>

/// Pin number for NeoPixel on our fake board
///
/// Really belongs in the board or core, not in NeoPixel
constexpr uint16_t PIN_NEOPIXEL = 6;

/// Fake NeoPixel, tracking only one color
class Adafruit_NeoPixel {
 public:
  /// Create NeoPixel "string" of n on pin
  ///
  /// Store but ignore the pin argument.
  /// Omitting the final neoPixelType argument, which defaults to GRB.
  explicit Adafruit_NeoPixel(uint16_t n, int16_t pin = 6) : n_(n), pin_(pin) {
    (void)pin_;
  }

  /// Start the NeoPixel string
  bool begin() {
    began_ = true;
    return true;
  }

  /// Store color as WGRB color. Such as with 0x00'ff'00'99u
  ///
  /// Prints error messages to stdout if preconditions fail.
  void setPixelColor(uint16_t n, uint32_t c);

  /// Show the stored color. Prints "\nLED: <hex>\n" to stdout.
  ///
  /// Prints error messages to stdout if preconditions fail.
  void show();

  /// Whether the NeoPixel operations have all been valid so far.
  ///
  /// Test use only, not part of the real NeoPixel interface.
  [[nodiscard]] bool valid() const { return valid_; }

 private:
  bool valid_ = true;
  uint16_t n_;
  int16_t pin_;

  bool began_ = false;
  uint32_t color_ = 0x00'00'00'00u;
};
#endif  // TLT_FIRMWARE_LIB_TLT_NATIVE_ARDUINO_SRC_ADAFRUIT_NEOPIXEL_H_
