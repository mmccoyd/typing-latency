// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "log.h"

#ifdef ARDUINO
#include <ArduinoLog.h>
#else
#include <cstdio>
#endif

namespace typing_latency_tester {
namespace log {

#ifdef ARDUINO

void notice(const char* msg, int32_t a, int32_t b) { ::Log.notice(msg, a, b); }
void noticeln(const char* msg) { ::Log.noticeln(msg); }

void trace(const char* msg) { ::Log.trace(msg); }
void trace(const char* msg, int32_t a, int32_t b) { ::Log.trace(msg, a, b); }
void traceln(const char* msg) { ::Log.traceln(msg); }

#else  // ARDUINO

void notice(const char* msg) { printf("Notice: %s", msg); }
void notice(const char* msg, int32_t a, int32_t b) {
  (void)msg;
  (void)a;
  (void)b;
}
void noticeln(const char* msg) { (void)msg; }

void trace(const char* msg) { (void)msg; }
void trace(const char* msg, int32_t a, int32_t b) {
  (void)msg;
  (void)a;
  (void)b;
}
void traceln(const char* msg) { (void)msg; }

#endif  // ARDUINO
}  // namespace log

// impl::Log log;
}  // namespace typing_latency_tester
