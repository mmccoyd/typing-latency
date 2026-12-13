// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// How it's wired:
// -   `CopyReads` rounds `at` to the nearest read and takes its slot in the
//     ring, so the ring's time 0 is slot 0 and the reads repeat every
//     16.384 ms, as the real stream's do.
// -   A span past the ring's end is copied in two runs, as the real stream
//     copies at its wrap, so the copy's cost matches the device's.
// -   Each call's entry closes the previous ms, so the per-ms figure is
//     everything the caller did between two copies; `Close` ends the last.

#include "benchmark/fake_ring_board.h"

#include <cstring>

namespace typing_latency_tester::impl {

std::expected<Microseconds, ReadsError> FakeRingBoard::CopyReads(
    Microseconds at, size_t count, uint16_t* out) {
  // Each call opens the next ms, so the time since the last opening is
  // the last ms's whole cost
  const Microseconds entry = real_.micros();
  if (opened_) {
    per_ms_.Add(std::chrono::duration_cast<SpanUs>(entry - last_entry_));
  }
  opened_ = true;
  last_entry_ = entry;

  // The nearest read, and its slot
  const uint64_t first =
      (at.count() + kReadPeriod.count() / 2) / kReadPeriod.count();
  const size_t start = first % kFakeRingReads;
  const size_t to_end = kFakeRingReads - start;
  if (count <= to_end) {
    std::memcpy(out, &ring_[start], count * sizeof(uint16_t));
  } else {
    std::memcpy(out, &ring_[start], to_end * sizeof(uint16_t));
    std::memcpy(out + to_end, &ring_[0], (count - to_end) * sizeof(uint16_t));
  }
  copy_.Add(std::chrono::duration_cast<SpanUs>(real_.micros() - entry));
  return kReadPeriod * first;
}

void FakeRingBoard::Reset() {
  per_ms_ = Stats{};
  copy_ = Stats{};
  opened_ = false;
}

void FakeRingBoard::Close() {
  if (opened_) {
    per_ms_.Add(
        std::chrono::duration_cast<SpanUs>(real_.micros() - last_entry_));
    opened_ = false;
  }
}

}  // namespace typing_latency_tester::impl
