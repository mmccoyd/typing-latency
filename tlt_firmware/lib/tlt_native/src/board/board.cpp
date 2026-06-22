// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board.h"

#include <cassert>

namespace typing_latency_tester {

Brightness BoardFake::Read() const { return Brightness{10}; }

impl::Microseconds BoardFake::micros() const { return micro_; }
impl::Milliseconds BoardFake::millis() const { return milli_; }

void BoardFake::delayMicroseconds(impl::Microseconds us) {
  micro_ += us;
  milli_ += impl::Milliseconds(us.count() / 1'000);
}
void BoardFake::delay(impl::Milliseconds ms) {
  // Avoid overflow when scaling to the 64-bit microsecond clock.
  assert(ms.count() < 0xFFFF'FFFF'FFFF'FFFFull / 1'000);
  micro_ += impl::Microseconds(ms.count() * 1'000);
  milli_ += ms;
}

void BoardFake::DelayRandomMicros(impl::Microseconds max) {
  // Deterministic stand-in for the hardware RNG: advance by half the span so
  // the fake clock stays reproducible across test runs.
  delayMicroseconds(impl::Microseconds(max.count() / 2));
}

}  // namespace typing_latency_tester
