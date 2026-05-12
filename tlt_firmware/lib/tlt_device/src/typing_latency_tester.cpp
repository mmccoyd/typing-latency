// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "typing_latency_tester.h"

#include <Adafruit_USBD_CDC.h>
#include <Arduino.h>
#include <ArduinoLog.h>
#include <SerialUART.h>

#include "board/board.h"
#include "board/print_impl.h"
#include "config.h"
#include "data_types.h"
#include "pal/rgb_led.h"
#include "pattern/pattern_list.h"
#include "report/final.h"
#include "report/hardware.h"
#include "report/message.h"
#include "sampler.h"
#include "util/refresh_hz.h"

namespace typing_latency_tester {

namespace {
BoardArduino board(kSensorPin);  // Board to type, read sensor, and time
// User selections
PatternList pattern_list;
RefreshHz refresh_hz;
// Outputs
WrapArduinoPrint serial_cdc(SerialTinyUSB);
WrapArduinoPrint debug_uart(Serial1);

/// Hardware debug UART baudrate: 921600 works well, or even twice that.
constexpr auto kDebugUartBaudrate = 921600u;

/// Start USB serial, send start message, and return ms time got it or -1
int StartUsbSerial() {
  const auto looking_for_serial_ms = ::millis();
  while (true) {
    if (SerialTinyUSB) {
      // Serial up
      rgb_led::Color(0x00'00'20'00u);  // Green
      // Report that as JSON compatible
      ::delay(10);  // A little more time for the listener
      // Send a one-line message that the board is up
      // Use timestamp after delay as a time sync message.
      auto got_serial_ms = ::millis();
      auto micros = board.micros().count();
      // Send hello message, using lowlevel TinyUSB
      SerialTinyUSB.printf(R"({ )"
                           R"("type": "board_boot",  )"
                           R"("data_format_version": "%s",  )"
                           R"("product": "Typing latency tester",  )"
                           R"("tester_board": "%s",  )"
                           R"("device_message_us": %9lu )"
                           "}\r\n",
                           kDataFormatVersion, kBoardName, micros);

      return got_serial_ms;
    }
    if (::millis() - looking_for_serial_ms > 3'000) {
      // Give up on serial.
      rgb_led::Color(0x00'00'00'20u);  // Blue
      return -1;
    }
  }
}
/// ArduinoLog xxxln() suffix function: Prepend CR \r before ending LF \n
void endLoglnWithCrLf(Print* _logOutput, int) { _logOutput->print("\r"); }
}  // namespace

void Setup() {
  const auto setup_start_ms = ::millis();

  // Debug: Hardware serial UART0
  Serial1.begin(kDebugUartBaudrate);
  // Init ArduinoLog on Serial1, with custom suffix of CR
  // So Log.xxxln() end with CR LF,
  // but Log.xxx() prep the next line to overwrite what they wrote.
  Log.begin(LOG_LEVEL_NOTICE, &Serial1);
  Log.setSuffix(endLoglnWithCrLf);
  Log.infoln("");
  Log.infoln("Begin: Typing Latency Tester UART0 debug.");
  Log.infoln("Setup started at %u ms.", setup_start_ms);

  // LED
  rgb_led::Setup(0x00'10'10'00u);  // Yellow

  // Keyboard HID: Setup
  board.Setup();

  // USB serial: To send application data to host in JSON
  // Wait for it to come up, and send boot message, or time out
  const auto got_serial_ms = StartUsbSerial();

  // Debug: Log if and when got the USB serial
  Log.infoln("USB serial at %d ms.", got_serial_ms);

  // Report hardware metrics over hardware serial port
  impl::RunHardwareMetrics(board, debug_uart);

  board.delay(impl::Milliseconds(500));
}

void ButtonMainPressed() {
  Log.traceln("--Button main: start --");
  auto pattern = pattern_list.Current();
  if (pattern) {
    Sampler sampler = Sampler(board, refresh_hz.Current(), *pattern);
    auto run_result = sampler.Run(serial_cdc);
    if (run_result) {
      report::UpdateCommon(sampler);
      report::SendTypedReport(board, sampler);
      report::SendSerialReport(board, serial_cdc, sampler);
      SendPostEndMsg(board, serial_cdc);
    }
  }
  Log.traceln("-- Button main: end --");
}

void ButtonSecondPressed() {
  Log.traceln("-- Button second: start --");
  // Switch pattern
  auto next_pattern = pattern_list.Next();

  if (!next_pattern) {
    // No patterns, so report that.
    board.Type("No patterns available.\n");
  } else {
    // Tell user what the new one is
    board.Type("Pattern '");
    board.Type((*next_pattern).name);
    board.Type("' selected.\n");  // No \r, as this is typed as a key.
  }

  Log.traceln("-- Button second: end --");
}

void ButtonThirdPressed() {
  Log.traceln("-- Button third: start --");

  // Change refresh index and inform user of new Hz
  refresh_hz.Next();
  board.Type("Refresh ");
  board.FormatFloatAndType(refresh_hz.Current());
  board.Type(" Hz selected.\n");

  Log.traceln("-- Button third: end --");
}

}  // namespace typing_latency_tester
