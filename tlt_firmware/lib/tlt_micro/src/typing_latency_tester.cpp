// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "typing_latency_tester.h"

#include <Adafruit_USBD_CDC.h>
#include <Arduino.h>
#include <ArduinoLog.h>
#include <SerialUART.h>

#include "board/board.h"
#include "board/keyboard.h"
#include "config.h"
#include "pal/rgb_led.h"
#include "pattern/pattern_list.h"
#include "report/report.h"
#include "sampler.h"
#include "system/chrono.h"
#include "system/hardware_metrics.h"

namespace typing_latency_tester {

namespace {
BoardArduino board = BoardArduino(kSensorPin);
PatternList pattern_list = PatternList(keyboard);

/// Hardware debug UART baudrate: 921600 works well, or even twice that.
constexpr auto kDebugUartBaudrate = 921600u;

/// Start USB serial, send start message, and return ms time got it or -1
int StartUsbSerial() {
  const auto looking_for_serial_ms = ::millis();
  while (true) {
    if (SerialTinyUSB) {
      // Serial up
      rgb_led::Color(0x00002000u);  // Green
      // Report that as JSON compatible
      ::delay(10);  // A little more time for the listener
      // Send a one-line message that the board is up
      // Use timestamp after delay as a time sync message.
      auto got_serial_ms = ::millis();
      SerialTinyUSB.printf(R"({ )"
                           R"("type": "board boot", )"
                           R"("board": "Typing latency tester", )"
                           R"("USB serial up ms": %6lu )"
                           "}\r\n",
                           got_serial_ms);
      return got_serial_ms;
    }
    if (::millis() - looking_for_serial_ms > 3000) {
      // Give up on serial.
      rgb_led::Color(0x00000020u);  // Blue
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
  rgb_led::Setup(0x00101000u);  // Yellow

  // Keyboard HID: Setup
  keyboard.Setup();

  // USB serial: To send application data to host in JSON
  // Wait for it to come up, and send boot message, or time out
  const auto got_serial_ms = StartUsbSerial();

  // Debug: Log if and when got the USB serial
  Log.infoln("USB serial at %d ms.", got_serial_ms);

  // Report hardware metrics over hardware serial port
  impl::RunHardwareMetrics(board, Serial1);

  board.delay(impl::Milliseconds(500));
}

void ButtonMainPressed() {
  Log.traceln("--Button main: start --");
  auto pattern = pattern_list.Current();
  if (pattern) {
    Sampler sampler = Sampler(board, *pattern);
    auto run_result = sampler.Run(SerialTinyUSB);
    if (run_result) {
      report::UpdateCommon(sampler);
      report::SendTypedReport(sampler);
      report::SendSerialReport(board, SerialTinyUSB, sampler);
    }
  }
  Log.traceln("-- Button main: end --");
}

void ButtonSecondPressed() {
  Log.traceln("-- Button second: start --");
  // Switch pattern
  pattern_list.Next();

  Log.traceln("-- Button second: end --");
}

}  // namespace typing_latency_tester
