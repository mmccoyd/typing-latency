// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "refresh/fit.h"

#include <ArduinoLog.h>

#include <array>
#include <charconv>
#include <cmath>
#include <tuple>

#include "refresh/lattice.h"

namespace typing_latency_tester {

namespace {

/// Render to a fixed number of places, as ArduinoLog's %D only does two.
std::array<char, 24> Fixed(double value, int places) {
  std::array<char, 24> buf{0};
  // The only failure is a short buffer, leaving it empty, which sane values
  // rule out.
  std::ignore = std::to_chars(buf.data(), buf.data() + buf.size() - 1, value,
                              std::chars_format::fixed, places);
  return buf;
}

}  // namespace

bool RefreshFit::IsAdoptable(impl::MicrosecondsF selected_period) const {
  const double se_ppm = period_se / period * 1e6;
  const double from_selected_ppm =
      std::fabs(period / selected_period - 1.0) * 1e6;
  return used >= kMinAdoptCrossings && se_ppm < kMaxAdoptSePpm &&
         from_selected_ppm <= kMaxAdoptFromSelectedPpm;
}

void RefreshFit::LogObserved() const {
  // Enough places to show a few ppm, which the rate's Hz alone wouldn't
  const auto period_text = Fixed(period.count(), 3);
  const auto hz_text = Fixed(1'000'000.0 / period.count(), 3);
  const auto se_text = Fixed(period_se.count() / period.count() * 1e6, 1);
  const auto rms_text = Fixed(resid_rms.count(), 1);
  Log.infoln("Refresh fit: period %s us, %s Hz, se %s ppm, rms %s us",
             period_text.data(), hz_text.data(), se_text.data(),
             rms_text.data());
  Log.infoln("Refresh fit: %u crossings over %u frames",
             static_cast<unsigned>(used), static_cast<unsigned>(frames));
}

bool AdoptFit(RefreshLattice& lattice, const RefreshFit& fit,
              impl::MicrosecondsF selected_period) {
  return fit.IsAdoptable(selected_period) &&
         lattice.Adopt(fit.period, fit.line_end);
}

}  // namespace typing_latency_tester
