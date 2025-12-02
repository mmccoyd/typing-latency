// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "board.h"

#include <chrono>
#include <cstdio>
#include <thread>

#include "board/rgb_led.h"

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

// Pins: Fake lame

int Board::analogRead() { return 5; }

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

// Serial: Real to stdio

size_t Board::print(int32_t val) { return printf("%d", val); }
size_t Board::print(const char* characters) {
  return fputs(characters, stdout);
}

size_t Board::println() { return puts(""); }
size_t Board::println(int32_t val) { return printf("%d\n", val); }
size_t Board::println(const char* characters) { return puts(characters); }

size_t Board::write(char character) { return putchar(character); }

// Keyboard: Empty

namespace {
// uint8_t constexpr conv_table[128][2] = {HID_ASCII_TO_KEYCODE};
// uint8_t constexpr report_id = 0;

/// Set keycode[0] to key_code for ascii input and send to HID
///
/// '\n' becomes HID_KEY_ENTER
// void TypeFromAscii(char ascii) {}
}  // namespace

size_t Board::typechar(char character) {
  (void)character;
  return 1;
}

size_t Board::type(int32_t val) {
  (void)val;
  return 1;
}

size_t Board::type(const char* characters) {
  (void)characters;
  return 1;
}

size_t Board::TypeKey(const Key& key) {
  (void)key;
  return 1;
}

// Keyboard timing tests: Empty

size_t Board::type_metrics_report() { return 0; }

}  // namespace impl

// Instance
impl::Board board;

}  // namespace typing_latency_tester
