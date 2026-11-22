// Define the pins used for sensor and buttons
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_CONFIG_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_CONFIG_H_

#include <array>
#include <cstddef>
#include <cstdint>

#include "data_types.h"

// spellchecker:ignore BBBXXXXX, SPARKFUN

// Any `#include` a board section needs goes above, outside the namespace

namespace typing_latency_tester {

// ================================
// === Board pin configuration  ===
// ================================

// Adjust the pin definitions for the board you use and how you wired it.
//
// If you add a new board, add a new ARDUINO_XXX section
// with the appropriate board pins and specifics.
//
// For PlatformIO builds, platform.ini sets the board and ARDUINO_XXX.

/// Alias for pin numbers, wide enough for the RP2350's 48 GPIO pins.
using Pin = uint8_t;

// Default board, with provided firmware
#ifdef ARDUINO_PIMORONI_TINY2350
constexpr auto kBoardName = "Pimoroni Tiny 2350";
constexpr Pin kSensorPin = 28;  // Analog input A2 is GPIO pin 28
constexpr Pin kButtonMainPin = 4;
constexpr Pin kButtonSecondPin = 6;
constexpr Pin kButtonThirdPin = 27;  // A1 is GPIO pin 27
// RGB LED, active low: the pin sinks the current
#define HAVE_RGB_LED_PINS
constexpr Pin kLedRedPin = 18;
constexpr Pin kLedGreenPin = 19;
constexpr Pin kLedBluePin = 20;
#endif

// === User custom board (my_foo_board)
//
// Custom board code constants
//
// ifdef guarded by an earlephilhower define matching
// the specific board desired.
//
// Edit for your board details and pin use.
//
// Pairs with an environment to build from in
// `tlt_firmware/platformio.ini`
//
// For more details, see
// typing-latency.ReadTheDocs.io | Build | Adapting to other boards
//
#ifdef ARDUINO_SOME_SUPPORTED_BOARD_BUT_FIND_WHAT_IS_NEEDED
constexpr auto kBoardName = "Pimoroni Tiny 2350";
constexpr Pin kSensorPin = 28;  // Analog input A2 is GPIO pin 28
constexpr Pin kButtonMainPin = 4;
constexpr Pin kButtonSecondPin = 6;
constexpr Pin kButtonThirdPin = 27;  // A1 is GPIO pin 27
#endif

// Remaining boards with provided firmware

#ifdef ARDUINO_PIMORONI_TINY2040
constexpr auto kBoardName = "Pimoroni Tiny 2040";
constexpr Pin kSensorPin = 28;  // Analog input A2 is GPIO pin 28
constexpr Pin kButtonMainPin = 4;
constexpr Pin kButtonSecondPin = 6;
constexpr Pin kButtonThirdPin = 27;  // A1 is GPIO pin 27
// RGB LED, active low: the pin sinks the current
#define HAVE_RGB_LED_PINS
constexpr Pin kLedRedPin = 18;
constexpr Pin kLedGreenPin = 19;
constexpr Pin kLedBluePin = 20;
#endif

#ifdef ARDUINO_ADAFRUIT_QTPY_RP2040
constexpr auto kBoardName = "Adafruit QT Py RP2040";
constexpr Pin kSensorPin = 27;       // Labeled A2, chip pin 27
constexpr Pin kButtonMainPin = 4;    // Labeled MI, chip pin 4
constexpr Pin kButtonSecondPin = 6;  // Labeled SCK, chip pin 6
constexpr Pin kButtonThirdPin = 3;   // Labeled MO, chip pin 3
#define HAVE_NEOPIXEL
#endif

#ifdef ARDUINO_SPARKFUN_PROMICRO_RP2040
constexpr auto kBoardName = "SparkFun Pro Micro RP2040";
constexpr Pin kSensorPin = 26;       // "A0"
constexpr Pin kButtonMainPin = 9;    // by the corner
constexpr Pin kButtonSecondPin = 7;  // more tucked in, so secondary
constexpr Pin kButtonThirdPin = 3;   // near the top
#define HAVE_NEOPIXEL
#endif

#ifdef ARDUINO_RASPBERRY_PI_PICO_2
constexpr auto kBoardName = "Raspberry Pi Pico 2";
constexpr Pin kSensorPin = 27;       // "A1"
constexpr Pin kButtonMainPin = 15;   // on left at very bottom
constexpr Pin kButtonSecondPin = 8;  // on left near middle
constexpr Pin kButtonThirdPin = 4;   // on left near top
#endif                               // ARDUINO_RASPBERRY_PI_PICO_2

#ifdef ARDUINO_SEEED_XIAO_RP2040
constexpr auto kBoardName = "Seeed Studio XIAO RP2040";
constexpr Pin kSensorPin = 28;       // A2 is chip pin 28
constexpr Pin kButtonMainPin = 4;    // D9 is chip pin 4
constexpr Pin kButtonSecondPin = 2;  // D8 is chip pin 2
constexpr Pin kButtonThirdPin = 3;   // D10 is chip pin 3
#define HAVE_NEOPIXEL
#endif  // ARDUINO_SEEED_XIAO_RP2040

#ifdef ARDUINO_SEEED_XIAO_RP2350
constexpr auto kBoardName = "Seeed Studio XIAO RP2350";
constexpr Pin kSensorPin = 28;       // A2 is chip pin 28
constexpr Pin kButtonMainPin = 4;    // D9 is chip pin 4
constexpr Pin kButtonSecondPin = 2;  // D8 is chip pin 2
constexpr Pin kButtonThirdPin = 3;   // D10 is chip pin 3
#define HAVE_NEOPIXEL
// The core's variant omits the WS2812 pins, so supply Seeed's wiki values
#ifndef PIN_NEOPIXEL
#define PIN_NEOPIXEL (22u)
#endif
#ifndef NEOPIXEL_POWER
#define NEOPIXEL_POWER (23u)
#endif
#endif  // ARDUINO_SEEED_XIAO_RP2350

// Native build, for testing on the native host computer.
#ifndef ARDUINO
constexpr auto kBoardName = "Native build";
constexpr Pin kSensorPin = 0;
constexpr Pin kButtonMainPin = 1;
constexpr Pin kButtonSecondPin = 2;
constexpr Pin kButtonThirdPin = 3;
#endif  // Not ARDUINO

// ====================================
// === System parameters below here ===
// ====================================

// How many AB transitions to time the latency of.
// Done by making passes through a subdivided monitor refresh interval.
// Three subintervals gives distinguishable colors in the graph.
// Ten passes gives good repetition.

/// Sample size
///
/// Subintervals of the refresh interval to use in latency timing.
/// Subintervals spread any sudden latency spikes across the refresh window.
/// They get different colors in the UI, so very many just blend together.
/// Using at least three makes the progression of the start times clearer.
constexpr size_t kSubIntervals = 3;  // >= 1
/// Passes to use in latency timing.
/// 30 total transitions is a good quick test.
/// 120 total transitions is enough for a smooth frequency distribution
/// over the refresh interval, such that any outliers stand out more
/// clearly in the histogram.
constexpr size_t kPasses = 10;  // >= 1
/// Number of AB transitions, resulting from subintervals and passes.
constexpr size_t kABTransitionsToTime = kSubIntervals * kPasses;
/// 2000 transitions is fine for the graph utility.
/// 3000 transitions makes the graph utility run out of JavaScript memory.
// Verify the above.
static_assert(kSubIntervals > 0,
              "Must use at least one subinterval to measure latency.");
static_assert(kPasses > 0, "Must use at least one pass to measure latency.");
static_assert(
    kABTransitionsToTime == kSubIntervals * kPasses,
    "kABTransitionsToTime must be the product of kSubIntervals and kPasses.");

/// Monitor refresh Hz options, selectable by the user with the tester.
//
// The first item is the initial selection when the tester is plugged in.
// Options can be added or removed in the source as desired.
// But they must all be the same type (int or float),
// and there must be at least one.
// Float allows an exact rate for a specific monitor,
// for use when the adaptive fit is turned off.
constexpr std::array kMonitorHzOptions{
    // xx.x,   // your monitor's Hz, replacing the whole list if desired

    60.0,  // laptop, universal          office basic legacy

    100.0,  // personal basic,           office budget newer

    120.0,  // laptop newer, tablet      office newer

    144.0,  // gaming common, personal nicer
    165.0,  // gaming newer, personal nicer

    240.0,  // gaming high end, OLED monitors

    // beyond 240 the period is short enough, at < 4.2 ms,
    // that a tidy distribution is less of a concern,
    // at least as a shipped default option.
};
static_assert(!kMonitorHzOptions.empty(),
              "Must have at least one monitor Hz option.");
static_assert(std::is_arithmetic_v<decltype(kMonitorHzOptions)::value_type>,
              "kMonitorHzOptions must be numeric.");
constexpr bool all_elements_one_or_greater = []() {
  for (const auto& hz : kMonitorHzOptions) {
    if (hz < 1.0) {
      return false;
    }
  }
  return true;
}();
static_assert(all_elements_one_or_greater,
              "All kMonitorHzOptions must be >= one.");

/// Adapt to the monitor refresh:
/// Whether a test's timed passes adjust the tester's view of the monitor
/// refresh interval.
/// On, the refresh start is re-synced after each pass of `AB` transitions,
/// the refresh period is fitted and used once the fit is good enough,
/// and later tests start with a good fit.
/// Off, the selected Hz and the sync before the first pass
/// are used for the whole test.
constexpr bool kAdaptToMonitorRefresh = true;

// ============================
// === Development tools    ===
// ============================

/// ADC raw capture, a development tool:
/// Whether to build the capture of raw DMA-fed ADC reads to the CDC
/// port, run by the dev button below.
/// The main button still runs a latency test, so one build does both.
/// Off for releases; the bursts don't fit the host utility's protocol.
constexpr bool kAdcRawCapture = false;
/// The dev button, A3 on the Tiny boards: runs whichever dev tool is
/// built, and only logs the press when none is.
/// Set it per board above if a tool is built for another.
constexpr Pin kButtonDevPin = 29;
static_assert(kButtonDevPin != kSensorPin && kButtonDevPin != kButtonMainPin &&
                  kButtonDevPin != kButtonSecondPin &&
                  kButtonDevPin != kButtonThirdPin,
              "kButtonDevPin must be a pin the board doesn't use.");

// ============================
// === Low level parameters ===
// ============================

// Usually below here don't need to be changed to adapt to a new board,
// or use.

/// The time span over which the B goal must hold,
/// measured on the subsample means,
/// to consider that the AB transition completed
/// at the first subsample of that run.
/// The tracker counts it in subsamples, `kBGoalHoldSubSamples`.
///
/// For example:
/// If this is 3 ms,
/// there need to be 3 ms of subsamples in a row satisfying the goal line.
/// With 50 µs subsample widths, this would be 60 subsamples.
/// For samples of `AAAAA..BB..BBB..`,
/// the transition is complete at the B starting the BBB sequence,
/// not at the first B.
constexpr auto kBGoalHold = impl::SpanMs{10};
static_assert(kBGoalHold >= impl::SpanMs{1});

/// Extra time span to sample past that needed to satisfy the final brightness.
/// This gives a bit longer view of whether the brightness has settled.
/// For example, if kBGoalHold is 3 ms, and kSamplingTailAfterHold
/// is 5 ms, the extra X samples to take would be `AAAAA..BB..BBBXXXXX`.
constexpr auto kSamplingTailAfterHold = impl::SpanMs{20};

/// JSON schema protocol version
constexpr auto kDataFormatVersion = "0.2.0-alpha.1";

/// Firmware version, this artifact's own version, not the release tag.
/// Bumped when the firmware changes, independently of the host utility
/// and the protocol, so a capture records which build produced it.
/// Also names the `.uf2` release assets, so the two can't disagree.
constexpr auto kFirmwareVersion = "0.1.0-alpha.10";

// Colors for the status LED.
// Here so they can be turned off or dimmed further if desired.

/// Status color set briefly at firmware boot.
/// Default off.
constexpr uint32_t kStatusColorBoot = 0x00'00'00'00u;
/// Status color set once UART is up and while setup is still running.
/// Default yellow (red+green), for nothing definitive yet.
// Different from the Tiny's hardware power-on weak red+green+blue
constexpr uint32_t kStatusColorSetupRunning = 0x00'10'04'00u;
/// Status color set once USB CDC is up.
/// Default green, for all good with logging up.
constexpr uint32_t kStatusColorUsbCdcUp = 0x00'00'10'00u;
/// Status color set once USB CDC startup timed out.
/// Default blue, for tester up, but logging might not be.
constexpr uint32_t kStatusColorUsbCdcStartTimeout = 0x00'00'00'10u;
/// Status color for fatal error.
/// Default red.
constexpr uint32_t kStatusColorFatalError = 0x00'50'00'00u;

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_CONFIG_H_
