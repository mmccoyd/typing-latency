/// Stub of ArduinoLog that does nothing, for testing code.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_NATIVE_ARDUINO_SRC_ARDUINOLOG_H_
#define TLT_FIRMWARE_LIB_TLT_NATIVE_ARDUINO_SRC_ARDUINOLOG_H_

#include "Print.h"

#define LOG_LEVEL_SILENT 0
#define LOG_LEVEL_FATAL 1
#define LOG_LEVEL_ERROR 2
#define LOG_LEVEL_WARNING 3
#define LOG_LEVEL_INFO 4
#define LOG_LEVEL_NOTICE 4
#define LOG_LEVEL_TRACE 5
#define LOG_LEVEL_VERBOSE 6

/// A do nothing ArduinoLog.
class Logging {
 public:
  Logging() = default;

  void begin(int level, Print* output, bool showLevel = true) {
    (void)level;
    (void)output;
    (void)showLevel;
  }

  template <class T, typename... Args>
  void info(T msg, Args...) {
    (void)msg;
  }
  template <class T, typename... Args>
  void infoln(T msg, Args...) {
    (void)msg;
  }

  template <class T, typename... Args>
  void warningln(T msg, Args...) {
    (void)msg;
  }

  template <class T, typename... Args>
  void errorln(T msg, Args...) {
    (void)msg;
  }

  template <class T, typename... Args>
  void trace(T msg, Args...) {
    (void)msg;
  }
  template <class T, typename... Args>
  void traceln(T msg, Args...) {
    (void)msg;
  }

  [[nodiscard]] int getLevel() const { return 0; }
};

extern Logging Log;
#endif  // TLT_FIRMWARE_LIB_TLT_NATIVE_ARDUINO_SRC_ARDUINOLOG_H_
