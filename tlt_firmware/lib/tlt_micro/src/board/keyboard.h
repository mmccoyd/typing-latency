// Keyboard interface and USB HID implementation
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_MICRO_SRC_BOARD_KEYBOARD_H_
#define TLT_FIRMWARE_LIB_TLT_MICRO_SRC_BOARD_KEYBOARD_H_

#include <cstddef>
#include <cstdint>

#include "pattern/key.h"

namespace typing_latency_tester {

/// Interface for typing over keyboard
class IKeyboard {
 public:
  virtual ~IKeyboard() = default;

  /// Type the key for a character
  virtual size_t Type(char character) = 0;
  /// Type the keys for the formating of an integer
  virtual size_t FormatAndType(int32_t val) = 0;
  /// Type the keys for a string
  virtual size_t Type(const char* characters) = 0;
  /// Type a Key
  virtual size_t Type(const Key& key) = 0;
};

/// USB HID keyboard implementation
class KeyboardHid : public IKeyboard {
 public:
  /// Setup USB HID keyboard
  bool Setup();

  size_t Type(char character) override;
  size_t FormatAndType(int32_t val) override;
  size_t Type(const char* characters) override;
  size_t Type(const Key& key) override;
};

extern KeyboardHid keyboard;

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_MICRO_SRC_BOARD_KEYBOARD_H_
