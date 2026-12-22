// Define the tester's device-neutral settings.
//
// Defines test size, Hz options, active patterns, versions, and status
// colors.
// Board names and pins are in `tlt_device`'s `board/pins.h`.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_CONFIG_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_CONFIG_H_

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

#include "data_types.h"
#include "pattern/patterns_defined.h"

// spellchecker:ignore BBBXXXXX

namespace typing_latency_tester {

// ====================================
// === System parameters below here ===
// ====================================

// How many AB transitions to time the latency of.
// Done by making passes through a subdivided monitor refresh interval.
// Three subintervals gives distinguishable colors in the graph.
// Ten passes gives good repetition.

/// Sample size.
///
/// Subintervals of the refresh interval to use in latency timing.
/// Subintervals spread any sudden latency spikes across the refresh window.
/// They get different colors in the UI, so very many just blend together.
/// Using at least three makes the progression of the start times clearer.
constexpr size_t kSubIntervals = 3;  // >= 1
/// Passes to use in latency timing.
///
/// 30 total transitions is a good quick test.
/// 120 total transitions is enough for a smooth frequency distribution
/// over the refresh interval, such that any outliers stand out more
/// clearly in the histogram.
constexpr size_t kPasses = 10;  // >= 1
/// Number of AB transitions, resulting from subintervals and passes.
constexpr size_t kABTransitionsToTime = kSubIntervals * kPasses;
// 2000 transitions is fine for the graph utility.
// 3000 transitions makes the graph utility run out of JavaScript memory.
// Verify the above.
static_assert(kSubIntervals > 0,
              "Must use at least one subinterval to measure latency.");
static_assert(kPasses > 0, "Must use at least one pass to measure latency.");
static_assert(
    kABTransitionsToTime == kSubIntervals * kPasses,
    "kABTransitionsToTime must stay the product of kSubIntervals and kPasses.");

/// Monitor refresh Hz settings the user can select with the Hz button.
///
/// The first is selected when the tester boots,
/// and the button cycles through them.
///
/// Hz can be added or removed from the list as desired.
/// But they must all be the same type (int or float),
/// and there must be at least one.
/// Float allows an exact rate for a specific monitor,
/// for use when the adaptive fit is turned off.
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
static_assert(std::ranges::all_of(kMonitorHzOptions,
                                  [](auto hz) { return hz >= 1; }),
              "All kMonitorHzOptions must be >= one.");

/// Patterns the user can select with the Pattern button.
///
/// The first is selected when the tester boots,
/// and the button cycles through them.
///
/// Any of the patterns declared in `pattern/patterns_defined.h` can
/// be listed, in any order.
constexpr std::array kPatternsActive{
    // The most accurate
    &patterns::kHash1,       //
    &patterns::kBackspace1,  //
    &patterns::kSpace1,      //
    // Handy if readings are difficult, but they inflate the reported latency
    &patterns::kHash3,       //
    &patterns::kBackspace3,  //
    &patterns::kSpace3,      //
    &patterns::kDrag3,       //
};
static_assert(!kPatternsActive.empty(),
              "Must have at least one active pattern.");
// To avoid user confusion in use, fail the build if a pattern is duplicated.
static_assert(std::ranges::all_of(kPatternsActive,
                                  [](const auto* pattern) {
                                    return std::ranges::count(kPatternsActive,
                                                              pattern) == 1;
                                  }),  // NOLINT(whitespace/indent_namespace)
              "Each active pattern must be listed only once.");

/// Whether a test's timed passes adapt to the monitor refresh.
///
/// On, the tester's view of the monitor refresh interval adjusts:
/// the refresh start is resynced after each pass of `AB` transitions,
/// the refresh period is fitted and used once the fit is good enough,
/// and later tests start with a good fit.
/// Off, the selected Hz and the sync before the first pass
/// are used for the whole test.
constexpr bool kAdaptToMonitorRefresh = true;

// ============================
// === Development tools    ===
// ============================

/// Whether to build the ADC raw capture, a development tool.
///
/// The capture sends raw DMA-fed ADC reads to the CDC port,
/// run by the dev button, `kButtonDevPin` in `tlt_device`'s
/// `board/pins.h`.
/// The main button still runs a latency test, so one build does both.
/// Off for releases; the bursts don't fit the host utility's protocol.
constexpr bool kAdcRawCapture = false;

/// Which timed test since boot should artificially fail, if any.
///
/// A development tool: the tests before it run as usual.
/// Then test 3, say, stops the stream at its start and the tester
/// reports the fatal error and hangs.
/// Released as 0 for never.
constexpr uint32_t kDevFatalAtTest = 0;

// ============================
// === Low level parameters ===
// ============================

// The settings below here don't usually need changes for a new board.

/// The time span over which the B goal must hold to complete a transition.
///
/// The hold is measured on the subsample means,
/// and the AB transition is considered completed
/// at the first subsample of that run.
/// The tracker counts it in subsamples, `kBGoalHoldSubSamples`.
///
/// For example:
/// If this is 3 ms,
/// there need to be 3 ms of subsamples in a row satisfying the goal line.
/// With 50 μs subsample widths, this would be 60 subsamples.
/// For samples of `AAAAA..BB..BBB..`,
/// the transition is complete at the B starting the BBB sequence,
/// not at the first B.
constexpr auto kBGoalHold = impl::SpanMs{10};
static_assert(kBGoalHold >= impl::SpanMs{1});

/// Extra time span to sample past that needed to satisfy the final brightness.
///
/// This gives a bit longer view of whether the brightness has settled.
/// For example, if `kBGoalHold` is 3 ms, and `kSamplingTailAfterHold`
/// is 5 ms, the extra X samples to take would be `AAAAA..BB..BBBXXXXX`.
constexpr auto kSamplingTailAfterHold = impl::SpanMs{20};

/// Whether each timed transition keeps every subsample.
///
/// With them the host can see what the goal crossing and hold were judged on.
/// For debugging or an exact measure.
/// Costs 2 bytes per subsample of static RAM, 24 KB at 600 ms, when on.
constexpr bool kRecordSubSamples = false;

/// JSON schema protocol version.
constexpr auto kDataFormatVersion = "0.2.0-alpha.1";

/// Firmware version, this artifact's own version, not the release tag.
///
/// Bumped when the firmware changes, independently of the host utility
/// and the protocol, so a capture records which build produced it.
/// Also names the `.uf2` release assets, so the two can't disagree.
constexpr auto kFirmwareVersion = "0.1.0-alpha.10";

// Colors for the status LED.
// Here so they can be turned off or dimmed further if desired.

/// Status color set briefly at firmware boot.
///
/// Default off.
constexpr uint32_t kStatusColorBoot = 0x00'00'00'00u;
/// Status color set once UART is up and while setup is still running.
///
/// Default yellow (red+green), for nothing definitive yet.
// Different from the Tiny's hardware power-on weak red+green+blue
constexpr uint32_t kStatusColorSetupRunning = 0x00'10'04'00u;
/// Status color set once USB CDC is up.
///
/// Default green, for all good with logging up.
constexpr uint32_t kStatusColorUsbCdcUp = 0x00'00'10'00u;
/// Status color set once USB CDC startup timed out.
///
/// Default blue, for tester up, but logging might not be.
constexpr uint32_t kStatusColorUsbCdcStartTimeout = 0x00'00'00'10u;
/// Status color for fatal error.
///
/// Default red.
constexpr uint32_t kStatusColorFatalError = 0x00'50'00'00u;

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_CONFIG_H_
