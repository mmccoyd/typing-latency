// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "log.h"

#include <ArduinoLog.h>

namespace typing_latency_tester {
namespace impl {

void Log::notice(const char* msg) { ::Log.notice(msg); }
void Log::notice(const char* msg, int32_t a, int32_t b) {
  ::Log.notice(msg, a, b);
}

void Log::noticeln(const char* msg) { ::Log.noticeln(msg); }

}  // namespace impl

impl::Log log;

}  // namespace typing_latency_tester
