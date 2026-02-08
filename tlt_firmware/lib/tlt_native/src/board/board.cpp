// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board.h"

#include <chrono>
#include <cstdio>
#include <thread>

namespace typing_latency_tester {

namespace {
// When "board" was booted. To mirror microcontroller clock reset at boot.
const auto boot_time = std::chrono::steady_clock::now();
}  // namespace

uint32_t BoardNative::Read() const { return 10; }

impl::Microseconds BoardNative::micros() const {
  const auto duration = std::chrono::steady_clock::now() - boot_time;
  return std::chrono::duration_cast<impl::Microseconds>(duration);
}
impl::Milliseconds BoardNative::millis() const {
  const auto duration = std::chrono::steady_clock::now() - boot_time;
  return std::chrono::duration_cast<impl::Milliseconds>(duration);
}

void BoardNative::delayMicroseconds(impl::Microseconds us) {
  std::this_thread::sleep_for(us);
}
void BoardNative::delay(impl::Milliseconds ms) {
  std::this_thread::sleep_for(ms);
}

}  // namespace typing_latency_tester
