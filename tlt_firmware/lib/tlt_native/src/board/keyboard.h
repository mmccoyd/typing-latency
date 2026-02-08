// Keyboard interface and do nothing implementation
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_HOST_SRC_BOARD_KEYBOARD_H_
#define TLT_FIRMWARE_LIB_TLT_HOST_SRC_BOARD_KEYBOARD_H_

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

/// Do nothing keyboard implementation
class KeyboardDoNothing : public IKeyboard {
 public:
  /// No nothing and return true.
  bool Setup() { return true; }

  /// Do nothing and return 0.
  size_t Type(char) override { return 0; }
  /// Do nothing and return 0.
  size_t FormatAndType(int32_t) override { return 0; }
  /// Do nothing and return 0.
  size_t Type(const char*) override { return 0; }
  /// Do nothing and return 0.
  size_t Type(const Key&) override { return 0; }
};

extern KeyboardDoNothing keyboard;

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_HOST_SRC_BOARD_KEYBOARD_H_
