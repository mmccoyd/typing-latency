// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board.h"

#include <chrono>
#include <cstdio>
#include <thread>

#include "pal/rgb_led.h"

namespace typing_latency_tester {
namespace impl {

namespace {
// When "board" was booted. To mirror microcontroller clock reset at boot.
const auto boot_time = std::chrono::steady_clock::now();
}  // namespace

// Setup
bool Board::Setup() {
  rgb_led::Setup(0x00101000u);  // Yellow

  return true;
}

// LED: Normal

void Board::Color(uint32_t color) { rgb_led::Color(color); }

// Timing: Real

Microseconds Board::micros() {
  const auto duration = std::chrono::steady_clock::now() - boot_time;
  return std::chrono::duration_cast<Microseconds>(duration);
}
Milliseconds Board::millis() {
  const auto duration = std::chrono::steady_clock::now() - boot_time;
  return std::chrono::duration_cast<Milliseconds>(duration);
}
void Board::delayMicroseconds(Microseconds us) {
  std::this_thread::sleep_for(us);
}
void Board::delay(Milliseconds ms) { std::this_thread::sleep_for(ms); }

}  // namespace impl

// Instance
impl::Board board;

}  // namespace typing_latency_tester
