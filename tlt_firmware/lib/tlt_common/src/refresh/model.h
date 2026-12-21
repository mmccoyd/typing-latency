// A monitor refresh model, learned from a run's `B` goal crossings.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_MODEL_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_MODEL_H_

#include <cstddef>
#include <cstdint>
#include <optional>
#include <tuple>

#include "data_types.h"
#include "refresh/crossing_window.h"
#include "refresh/fit.h"
#include "refresh/lattice.h"

namespace typing_latency_tester {

/// Which period a run's presses are scheduled against.
enum class PeriodSource : std::uint8_t {
  /// The user-selected Hz, as a period.
  kSelected,
  /// Fit by an earlier run.
  kEarlierFit,
  /// Fit during this run.
  kFit,
};

/// The monitor's refresh as a run sees it, fed the run's `B` goal crossings.
///
/// Holds
///
/// - the start period and its source (`kSelected` or `kEarlierFit`),
/// - whether it adapts from that,
/// - the `RefreshLattice` the run's presses are scheduled on,
/// - the `CrossingWindow` of the run's latest crossings,
/// - the `RefreshFit` of them.
///
/// `Sampler::Run` should call its methods in the order:
///
/// - `SeedStart`, once, at the sync pass's first crossing
/// - `NoteCrossing`, at each crossing of the sync and timed passes
/// - `EndSync`, after the sync pass
/// - `EndPass`, after each timed pass
/// - `LogFit`, after the last pass
///
/// The accessors serve the `end` report and the next run's start.
///
/// If the model is static (`adapt` false),
/// the whole run uses the interval start from the sync pass
/// and the selected or earlier_fit period.
/// It still fits the `B` goal crossings to include in the report.
///
/// It has no clock: the caller supplies the crossing times,
/// and the caller times the pass end itself for the log.
class RefreshModel {
 public:
  /// Constructs on an earlier test's fitted period, else the selected period.
  ///
  /// `adapt` false makes the model static; see the class comment.
  RefreshModel(impl::MicrosecondsF selected_period,
               std::optional<impl::MicrosecondsF> earlier_fit_period,
               bool adapt);

  // Adding to the model

  /// Seeds the lattice's phase from the sync pass.
  ///
  /// Seeds from the first crossing or from its last press when none crossed.
  void SeedStart(impl::Microseconds start) { lattice_.set_start(start); }

  /// Adds a `B` goal crossing to the pass's set and the fit's window.
  void NoteCrossing(impl::Microseconds cross_at) {
    lattice_.NoteCrossing(cross_at);
    crossings_.Note(cross_at);
  }

  /// Ends sync pass: moves the interval start onto the `B` crossings, if good.
  void EndSync() { std::ignore = lattice_.EndPass(); }

  /// Ends timed pass: refits the period; if adapting, moves the lattice.
  ///
  /// If adapting, resync the phase to the pass's crossings
  /// and put the lattice on the fit once it's good enough.
  /// The fit compares all pairs of crossings, the run's largest compute cost.
  void EndPass(size_t pass);

  /// Logs what the run's last fit saw, and how long the last pass end took.
  void LogFit(impl::SpanUs pass_end_took) const;

  // Accessors

  /// The lattice presses are scheduled on, for `RefreshDelay` and offsets.
  [[nodiscard]] const RefreshLattice& lattice() const { return lattice_; }

  /// Monitor refresh period the user selected, which bounds any fit.
  [[nodiscard]] impl::MicrosecondsF selected_period() const {
    return selected_period_;
  }

  /// Period the run schedules its presses against until it adopts a fit.
  [[nodiscard]] impl::MicrosecondsF start_period() const {
    return start_period_;
  }

  /// The period fitted by the latest pass end.
  ///
  /// Empty unless it's good enough to start a later run from.
  [[nodiscard]] std::optional<impl::MicrosecondsF> fitted_period() const {
    return fitted_period_;
  }

  /// The period the latest pass's presses were scheduled against.
  [[nodiscard]] impl::MicrosecondsF final_period() const {
    return final_period_;
  }

  /// Where that final period came from.
  ///
  /// Recorded with the period, so the two describe the same presses:
  /// the pass end that first adopts still reports the start period.
  /// Once any pass adopted, the lattice stays on this run's fit: a later pass
  /// whose fit wasn't adoptable leaves it where the last adoption put it.
  [[nodiscard]] PeriodSource final_period_source() const {
    return final_source_;
  }

  /// The fit of the run's latest crossings, good enough to adopt or not.
  [[nodiscard]] const std::optional<RefreshFit>& fit() const { return fit_; }

 private:
  // Run inputs
  const impl::MicrosecondsF selected_period_;
  const impl::MicrosecondsF start_period_;
  const PeriodSource start_source_;
  const bool adapt_;  // Whether the timed passes' crossings change the lattice

  // Working state, fed by the passes
  RefreshLattice lattice_;
  CrossingWindow crossings_;
  std::optional<RefreshFit> fit_;  // Latest pass end's fit, adopted or not
  std::optional<size_t> first_adopted_pass_;

  // Results, for the end report and the next run
  impl::MicrosecondsF final_period_{0.0};
  PeriodSource final_source_;
  std::optional<impl::MicrosecondsF> fitted_period_;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_MODEL_H_
