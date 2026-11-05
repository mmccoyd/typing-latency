// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "refresh/fit.h"

#include <ArduinoLog.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cmath>
#include <tuple>

namespace typing_latency_tester {

namespace {

/// A gap rounding further than this from a whole frame skips the crossing.
constexpr double kMaxGapRoundingFrames = 0.35;

/// Pairs of crossings the median slope compares, at most.
constexpr size_t kMaxFitPairs = kMaxFitCrossings * (kMaxFitCrossings - 1) / 2;

/// Scratch for the medians, too large for the stack.
std::array<double, kMaxFitPairs> median_scratch;

/// A crossing as its frame count and its distance from the seed's line.
///
/// Fitting that small distance keeps the sums well away from the run's
/// squared microseconds, and its slope is the period's distance from the seed.
struct FitPoint {
  double frame;
  double from_seed_us;
};

/// A line through the `FitPoint`s.
struct FitLine {
  double slope;
  double intercept;

  [[nodiscard]] double ResidualOf(const FitPoint& point) const {
    return point.from_seed_us - (intercept + slope * point.frame);
  }
};

/// Fill `points` from the crossings, returning how many were kept.
size_t CountFrames(const impl::Microseconds* crossings, size_t count,
                   double seed_us,
                   std::array<FitPoint, kMaxFitCrossings>& points) {
  // The first crossing roots the count, at frame zero
  points[0] = {0.0, 0.0};
  size_t kept = 1;
  auto last_kept = crossings[0];
  double frame = 0.0;

  for (size_t i = 1; i < count; ++i) {
    // Round the gap to whole frames, skipping one that doesn't round cleanly
    const double gap_frames =
        static_cast<double>((crossings[i] - last_kept).count()) / seed_us;
    const double gap = std::round(gap_frames);
    if (std::fabs(gap_frames - gap) > kMaxGapRoundingFrames) {
      continue;
    }

    // Keep it, as its distance from where the seed's line puts that frame
    frame += gap;
    last_kept = crossings[i];
    const auto elapsed =
        static_cast<double>((crossings[i] - crossings[0]).count());
    points[kept++] = {frame, elapsed - frame * seed_us};
  }
  return kept;
}

/// The middle of the first `count` scratch values, reordering them.
double MedianOfScratch(size_t count) {
  const auto middle = median_scratch.begin() + count / 2;
  std::nth_element(median_scratch.begin(), middle,
                   median_scratch.begin() + count);
  return *middle;
}

/// The line of median slope and median intercept, which a minority of bad
/// crossings can't pull. Empty when every point is on one frame.
std::optional<FitLine> MedianLine(
    const std::array<FitPoint, kMaxFitCrossings>& points, size_t count) {
  // The slope between each pair of points on different frames
  size_t pairs = 0;
  for (size_t i = 0; i < count; ++i) {
    for (size_t j = i + 1; j < count; ++j) {
      if (points[j].frame != points[i].frame) {
        median_scratch[pairs++] = (points[j].from_seed_us -
                                   points[i].from_seed_us) /
                                  (points[j].frame - points[i].frame);
      }
    }
  }
  if (pairs == 0) {
    return std::nullopt;
  }
  const double slope = MedianOfScratch(pairs);

  // The intercept each point implies at that slope
  for (size_t i = 0; i < count; ++i) {
    median_scratch[i] = points[i].from_seed_us - slope * points[i].frame;
  }
  return FitLine{slope, MedianOfScratch(count)};
}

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

std::optional<RefreshFit> FitRefresh(const impl::Microseconds* crossings,
                                     size_t count,
                                     impl::MicrosecondsF seed_period) {
  // Return early if bad input
  if (crossings == nullptr || count < kMinFitCrossings ||
      count > kMaxFitCrossings || seed_period.count() <= 0.0) {
    return std::nullopt;
  }

  // Skipping can leave too few to fit
  std::array<FitPoint, kMaxFitCrossings> points;
  const double seed_us = seed_period.count();
  const size_t kept = CountFrames(crossings, count, seed_us, points);
  if (kept < kMinFitCrossings) {
    return std::nullopt;
  }

  // Find the line a minority of bad crossings can't pull
  const auto median_line = MedianLine(points, kept);
  if (!median_line) {
    return std::nullopt;
  }

  // Sum just the crossings on that line
  double used = 0.0;
  double sum_frame = 0.0;
  double sum_from_seed = 0.0;
  double sum_frame_sq = 0.0;
  double sum_frame_from_seed = 0.0;
  double first_frame = 0.0;
  double last_frame = 0.0;
  for (size_t i = 0; i < kept; ++i) {
    if (std::fabs(median_line->ResidualOf(points[i])) >
        kMaxFitOffLine.count()) {
      continue;
    }
    if (used == 0.0) {
      first_frame = points[i].frame;
    }
    last_frame = points[i].frame;
    used += 1.0;
    sum_frame += points[i].frame;
    sum_from_seed += points[i].from_seed_us;
    sum_frame_sq += points[i].frame * points[i].frame;
    sum_frame_from_seed += points[i].frame * points[i].from_seed_us;
  }
  // The medians only stand for a line most of the crossings agree on.
  // A wrong Hz selection can leave a few on a line by chance.
  if (used < static_cast<double>(kMinFitCrossings) ||
      used * 2.0 <= static_cast<double>(count)) {
    return std::nullopt;
  }

  // Too few frames between them leaves no lever arm to fit along
  const double frame_spread = sum_frame_sq - sum_frame * sum_frame / used;
  if (frame_spread <= 0.0) {
    return std::nullopt;
  }

  // Least squares through the kept crossings
  FitLine line{};
  line.slope =
      (sum_frame_from_seed - sum_frame * sum_from_seed / used) / frame_spread;
  line.intercept = (sum_from_seed - line.slope * sum_frame) / used;

  // Grade the line by how tightly the kept crossings sit on it
  double sum_resid_sq = 0.0;
  for (size_t i = 0; i < kept; ++i) {
    const double resid = line.ResidualOf(points[i]);
    if (std::fabs(median_line->ResidualOf(points[i])) <=
        kMaxFitOffLine.count()) {
      sum_resid_sq += resid * resid;
    }
  }
  const double resid_rms = std::sqrt(sum_resid_sq / (used - 2.0));

  RefreshFit fit;
  fit.period = impl::MicrosecondsF{seed_us + line.slope};
  fit.line_end =
      crossings[0] +
      std::chrono::round<impl::Microseconds>(impl::MicrosecondsF{
          line.intercept + (seed_us + line.slope) * last_frame});
  fit.resid_rms = impl::MicrosecondsF{resid_rms};
  fit.period_se = impl::MicrosecondsF{resid_rms / std::sqrt(frame_spread)};
  fit.frames = static_cast<uint32_t>(last_frame - first_frame);
  fit.used = static_cast<uint32_t>(used);
  return fit;
}

bool RefreshFit::IsAdoptable(impl::MicrosecondsF selected_period) const {
  const double se_ppm = period_se / period * 1e6;
  const double from_selected_ppm =
      std::fabs(period / selected_period - 1.0) * 1e6;
  return used >= kMinAdoptCrossings && se_ppm < kMaxAdoptSePpm &&
         from_selected_ppm <= kMaxAdoptFromSelectedPpm;
}

bool AdoptFit(RefreshLattice& lattice, const CrossingWindow& window,
              impl::MicrosecondsF seed_period,
              impl::MicrosecondsF selected_period) {
  const auto fit = window.Fit(seed_period);
  if (!fit || !fit->IsAdoptable(selected_period)) {
    return false;
  }
  lattice.Adopt(fit->period, fit->line_end);
  return true;
}

void CrossingWindow::Note(impl::Microseconds cross_at) {
  // Once full, slide the rest down over the oldest
  if (count_ == crossings_.size()) {
    std::copy(crossings_.begin() + 1, crossings_.end(), crossings_.begin());
    --count_;
  }
  crossings_[count_++] = cross_at;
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

}  // namespace typing_latency_tester
