// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "typing_latency_tester.h"

#include <Adafruit_USBD_CDC.h>
#include <Arduino.h>
#include <ArduinoLog.h>
#include <SerialUART.h>

#include <optional>

#include "adc/raw_capture.h"
#include "adc/stream.h"
#include "board/board.h"
#include "board/pins.h"
#include "board/print_impl.h"
#include "config.h"
#include "data_types.h"
#include "pal/rgb_led.h"
#include "pattern/patterns_active.h"
#include "refresh/user_hz_selection.h"
#include "report/boot_metrics.h"
#include "report/final.h"
#include "report/message.h"
#include "sampler.h"

namespace typing_latency_tester {

namespace {
// Board to type, read sensor, and time
constinit BoardArduino board(kSensorPin);

// User selections
/// Current pattern, initialized at compile time, so ready before `Setup()`.
constinit PatternsActive patterns_active;
constinit UserHzSelection hz_selection;

// State
/// Refresh period fitted by an earlier test, saved until the Hz changes.
constinit std::optional<impl::MicrosecondsF> earlier_fit_period;
/// Tests started since boot, counted for `kDevFatalAtTest`.
constinit uint32_t tests_started = 0;

// Outputs
constinit WrapArduinoPrint serial_cdc(SerialTinyUSB);
constinit WrapArduinoPrint debug_uart(Serial1);

/// Hardware debug UART baudrate: 921600 works well, or even twice that.
constexpr auto kDebugUartBaudrate = 921600u;

/// Starts USB serial, sends start message, returns ms time it came up.
std::optional<uint32_t> StartUsbSerial() {
  const auto looking_for_serial_ms = ::millis();
  while (true) {
    if (SerialTinyUSB) {
      // USB CDC Serial up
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
                           R"("product": "Typing Latency Tester",  )"
                           R"("tester_board": "%s",  )"
                           R"("firmware_version": "%s",  )"
                           R"("device_message_us": %9u )"
                           "}\r\n",
                           kDataFormatVersion, kBoardName, kFirmwareVersion,
                           static_cast<uint32_t>(micros));

      return got_serial_ms;
    }
    if (::millis() - looking_for_serial_ms > 3'000) {
      // Give up on USB serial.
      return std::nullopt;
    }
  }
}
/// ArduinoLog xxxln() suffix function: Prepend CR \r before ending LF \n.
void EndLoglnWithCrLf(Print* output, int /*log_level*/) { output->print("\r"); }
}  // namespace

void Setup() {
  // Init UART0 and Log; Setup board; Start USB CDC; Start ADC; Report metrics.
  const auto log_setup_start_ms = ::millis();

  // LED: Off
  rgb_led::Setup(kStatusColorBoot);

  // Debug: Hardware serial UART0
  Serial1.begin(kDebugUartBaudrate);
  // Init ArduinoLog on Serial1, with custom suffix of CR
  // So Log.xxxln() end with CR LF,
  // but Log.xxx() prep the next line to overwrite what they wrote.
  Log.begin(LOG_LEVEL_NOTICE, &Serial1);
  Log.setSuffix(EndLoglnWithCrLf);
  Log.infoln("");
  Log.infoln("Begin: Typing Latency Tester UART0 debug.");
  Log.infoln("Setup started at %u ms.", log_setup_start_ms);

  // LED: UART up
  rgb_led::Color(kStatusColorSetupRunning);

  // Keyboard HID: Setup
  board.Setup();

  // USB serial: To send application data to host in JSON
  // Wait for it to come up, and send boot message, or time out
  const auto got_serial_ms = StartUsbSerial();

  // Debug: Log when the USB serial came up, or that it didn't
  if (got_serial_ms) {
    Log.infoln("USB serial came up at %u ms.", *got_serial_ms);
  } else {
    Log.infoln("USB serial didn't come up before its timeout.");
  }

  // The ADC stream runs from boot, and owns the ADC once started; every
  // sample is reduced from it, the metrics' bursts included
  adc::stream::Start();

  // Report hardware metrics over hardware serial port
  impl::RunBootMetrics(board, debug_uart);

  board.delay(impl::SpanMs{500});

  // LED: Ready, and whether USB CDC came up before its timeout
  if (got_serial_ms) {
    rgb_led::Color(kStatusColorUsbCdcUp);
  } else {
    rgb_led::Color(kStatusColorUsbCdcStartTimeout);
  }
}

void ButtonMainPressed() {
  // Get pattern and refresh interval; sample on board; type and send reports
  Log.traceln("-- Button main: start --");

  // Dev: If enabled, on the chosen test, stop the stream to show a fatal error.
  // Compiled out when `kDevFatalAtTest` == 0.
  if constexpr (kDevFatalAtTest != 0) {
    tests_started++;
    if (tests_started == kDevFatalAtTest) {
      adc::stream::StopForFatalTest();
    }
  }

  const Pattern& pattern = patterns_active.Current();

  // Start from a period an earlier test fitted, else from the selected Hz
  Sampler sampler =
      Sampler(board, hz_selection.Period(), earlier_fit_period, pattern);
  auto run_result = sampler.Run(serial_cdc);

  // Keep a good fit for the next test; a run without one keeps the last
  if (const auto fitted_period = sampler.refresh_model().fitted_period();
      fitted_period) {
    earlier_fit_period = fitted_period;
  }

  if (run_result) {
    const auto summary = report::Summarize(sampler.latencies());
    report::SendTypedReport(board, summary);
    report::SendSerialReport(board, serial_cdc, sampler, summary);
    SendPostEndMsg(board, serial_cdc);
  }

  Log.traceln("-- Button main: end --");
}

void ButtonSecondPressed() {
  // Advance patterns_active to next; type the new pattern name.
  Log.traceln("-- Button second: start --");

  const Pattern& next_pattern = patterns_active.Next();
  board.Type(next_pattern.name);
  board.Type(" set, ");  // short, as these accumulate on the line.

  Log.traceln("-- Button second: end --");
}

void ButtonThirdPressed() {
  // Advance refresh_hz to next; forget any fit of the old Hz; type the new Hz.
  Log.traceln("-- Button third: start --");

  hz_selection.Next();
  earlier_fit_period.reset();
  board.FormatFloatAndType(static_cast<float>(hz_selection.Current()));
  board.Type(" Hz set, ");  // short, as these accumulate on the line.

  Log.traceln("-- Button third: end --");
}

void ButtonDevPressed() {
  // Dev slot: run whichever dev tool is built, else just say so
  if constexpr (kAdcRawCapture) {
    // Raw ADC bursts of the current pattern, sent to the host
    Log.traceln("-- Button dev: ADC capture start --");
    adc::raw_capture::Run(board, serial_cdc, patterns_active.Current());
    Log.traceln("-- Button dev: ADC capture end --");
  } else {
    Log.infoln("Button dev: no dev tool built");
  }
}

}  // namespace typing_latency_tester
