/// Stub of ArduinoLog that does nothing, for testing code.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef ARDUINOLOG_H
#define ARDUINOLOG_H

#include "Print.h"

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
  void notice(T msg, Args...) {
    (void)msg;
  };
  template <class T, typename... Args>
  void noticeln(T msg, Args...) {
    (void)msg;
  };

  template <class T, typename... Args>
  void trace(T msg, Args...) {
    (void)msg;
  };
  template <class T, typename... Args>
  void traceln(T msg, Args...) {
    (void)msg;
  };
};

extern Logging Log;
#endif  // ARDUINOLOG_H