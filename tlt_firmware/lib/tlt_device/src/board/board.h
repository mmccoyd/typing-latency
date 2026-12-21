// Type, read light sensor, get time, or delay on Arduino.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_BOARD_BOARD_H_
#define TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_BOARD_BOARD_H_

#include <cstdint>
#include <expected>
#include <span>
#include <string_view>

#include "data_types.h"
#include "pal/board.h"
#include "pattern/key.h"
#include "pattern/key_seq.h"
#include "util/hid_times.h"

namespace typing_latency_tester {

/// Type, read light sensor, get time, or delay on Arduino.
class BoardArduino : public Board {
 public:
  /// Constructs the board, ignoring the argument.
  ///
  /// The sensor pin is the ADC stream's, `kSensorPin`.
  /// The argument stays so the device and the fakes construct alike.
  constexpr explicit BoardArduino(uint32_t /*sensor_pin*/) {}

  // Prevent copying and moving the singleton
  BoardArduino(const BoardArduino&) = delete;
  BoardArduino& operator=(const BoardArduino&) = delete;
  BoardArduino(BoardArduino&&) = delete;
  BoardArduino& operator=(BoardArduino&&) = delete;

  /// Sets up keyboard aspects.
  bool Setup();

  /// The built board's `kBoardName`.
  [[nodiscard]] std::string_view Name() const override;

  size_t Type(char character) override;
  size_t Type(std::string_view characters) override;
  size_t FormatAndType(int32_t val) override;
  size_t FormatFloatAndType(float val) override;

  [[nodiscard]] HidTimes Type(const Key& key) override;
  size_t Type(const KeySeq& keys) override;

  /// From the ADC stream's ring, once it's started.
  [[nodiscard]] std::expected<impl::Microseconds, ReadsError> CopyReads(
      impl::Microseconds at, std::span<uint16_t> out) override;

  [[nodiscard]] impl::Microseconds micros() const override;
  [[nodiscard]] impl::Milliseconds millis() const override;

  void delayMicroseconds(impl::SpanUs us) override;
  void delay(impl::SpanMs ms) override;
};

}  // namespace typing_latency_tester

extern "C" {
extern void tud_hid_report_complete_cb(uint8_t, uint8_t const*, uint16_t);
}

#endif  // TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_BOARD_BOARD_H_
