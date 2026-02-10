// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board.h"

#include <cassert>
#include <chrono>
#include <thread>

namespace typing_latency_tester {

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

}  // namespace typing_latency_tester
