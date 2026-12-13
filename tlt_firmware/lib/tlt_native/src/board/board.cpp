// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board/board.h"

#include <chrono>

namespace typing_latency_tester {

std::expected<impl::Microseconds, ReadsError> BoardFake::CopyReads(
    impl::Microseconds at, std::span<uint16_t> out) {
  // Block until the last read has landed: the clock moves as delay does
  const impl::Microseconds end = at + kReadPeriod * out.size();
  if (micro_ < end) {
    AdvanceClock(end - micro_);
  }
  // Lapped once the span's first read is older than the ring keeps
  if (micro_ - at > kRingSpan) {
    return std::unexpected(ReadsError::kLapped);
  }
  // Each read is the source at its own time
  for (size_t i = 0; i < out.size(); ++i) {
    out[i] = source_(at + kReadPeriod * i);
  }
  return at;
}

impl::Microseconds BoardFake::micros() const { return micro_; }
impl::Milliseconds BoardFake::millis() const { return milli_; }

void BoardFake::delayMicroseconds(impl::SpanUs us) { AdvanceClock(us); }
void BoardFake::delay(impl::SpanMs ms) { AdvanceClock(ms); }

void BoardFake::AdvanceClock(impl::Microseconds by) {
  // The ms clock floors each advance, as the µs one is the reference
  micro_ += by;
  milli_ += std::chrono::duration_cast<impl::Milliseconds>(by);
}

}  // namespace typing_latency_tester
