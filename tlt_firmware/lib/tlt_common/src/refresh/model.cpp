// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "refresh/model.h"

#include <ArduinoLog.h>

namespace typing_latency_tester {

RefreshModel::RefreshModel(
    impl::MicrosecondsF selected_period,
    std::optional<impl::MicrosecondsF> earlier_fit_period, bool adapt)
    : selected_period_(selected_period),
      start_period_(earlier_fit_period.value_or(selected_period)),
      start_source_(earlier_fit_period ? PeriodSource::kEarlierFit
                                       : PeriodSource::kSelected),
      adapt_(adapt),
      lattice_(start_period_),
      final_source_(start_source_) {}

void RefreshModel::EndPass(size_t pass) {
  // Save the period this pass used and its source, before the lattice is
  // updated. On the last pass, they're the run's final period and source.
  final_period_ = lattice_.Period();
  final_source_ = first_adopted_pass_ ? PeriodSource::kFit : start_source_;

  // Fit the refresh period from the latest crossings, needed for end report.
  fit_ = crossings_.Fit(start_period_);

  // Static model returns with the lattice unchanged.
  if (!adapt_) {
    return;
  }

  // Re-sync the refresh start to this pass's crossing times.
  if (const auto update = lattice_.EndPass(); update) {
    Log.traceln("Refresh start moved by %D us", update->count());
  }

  // Once the fit is good enough, put the lattice on it. Its line replaces
  // that move, so a bad pass doesn't pull the lattice off.
  const bool adopted = fit_ && fit_->IsAdoptable(selected_period_);
  if (adopted) {
    lattice_.Adopt(fit_->period, fit_->line_end);
    if (!first_adopted_pass_) {
      first_adopted_pass_ = pass;
    }
  }

  // Save the period the lattice ended on, for later runs to start from.
  // Adopted at this pass end means the fit is good as the run ends.
  fitted_period_ = adopted ? std::optional{fit_->period} : std::nullopt;
}

void RefreshModel::LogFit(impl::Microseconds pass_end_took) const {
  Log.infoln("Refresh fit: started from period %D us", start_period_.count());
  if (fit_) {
    fit_->LogObserved();
  } else {
    Log.infoln("Refresh fit: none, from %u crossings",
               static_cast<unsigned>(crossings_.Count()));
  }
  Log.infoln("Refresh fit: pass end took %u us",
             static_cast<unsigned>(pass_end_took.count()));
  if (first_adopted_pass_) {
    Log.infoln("Refresh fit: adopted from the end of pass %u",
               static_cast<unsigned>(*first_adopted_pass_));
  } else {
    Log.infoln("Refresh fit: never adopted");
  }
}

}  // namespace typing_latency_tester
