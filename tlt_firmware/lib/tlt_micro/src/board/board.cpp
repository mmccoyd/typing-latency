// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board/board.h"

#include <Arduino.h>

namespace typing_latency_tester {

uint32_t BoardArduino::Read() const { return analogRead(pin_); }

impl::Microseconds BoardArduino::micros() const {
  return impl::Microseconds(::micros());
}
impl::Milliseconds BoardArduino::millis() const {
  return impl::Milliseconds(::millis());
}
void BoardArduino::delayMicroseconds(impl::Microseconds us) {
  ::delayMicroseconds(us.count());
}
void BoardArduino::delay(impl::Milliseconds ms) { ::delay(ms.count()); }

}  // namespace typing_latency_tester
