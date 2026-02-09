// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board.h"

#include <cassert>
#include <chrono>
#include <thread>

namespace typing_latency_tester {

// == BoardFake ==

uint32_t BoardFake::Read() const { return 10; }

impl::Microseconds BoardFake::micros() const { return micro_; }
impl::Milliseconds BoardFake::millis() const { return milli_; }

void BoardFake::delayMicroseconds(impl::Microseconds us) {
  micro_ += us;
  milli_ += impl::Milliseconds(us.count() / 1000);
}
void BoardFake::delay(impl::Milliseconds ms) {
  assert(ms.count() < 0xFFFFFFFF / 1000);  // Avoid overflow in microseconds
  micro_ += impl::Microseconds(ms.count() * 1000);
  milli_ += ms;
}

// == BoardNative ==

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
