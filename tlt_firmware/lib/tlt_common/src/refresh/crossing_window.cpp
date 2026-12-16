// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "refresh/crossing_window.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <span>

namespace typing_latency_tester {

namespace {

/// A gap rounding further than this from a whole frame skips the crossing.
constexpr double kMaxGapRoundingFrames = 0.35;

/// Pairs of crossings the median slope compares, at most.
constexpr size_t kMaxFitPairs = kMaxFitCrossings * (kMaxFitCrossings - 1) / 2;

/// Scratch for the medians, too large for the stack.
constinit std::array<double, kMaxFitPairs> median_scratch{};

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

/// Fills `storage` from the crossings, returning the points kept.
std::span<const FitPoint> PointsOnFrames(
    std::span<const impl::Microseconds> crossings, double seed_us,
    std::array<FitPoint, kMaxFitCrossings>& storage) {
  // The first crossing roots the count, at frame zero
  auto kept_end = storage.begin();
  *kept_end++ = FitPoint{.frame = 0.0, .from_seed_us = 0.0};
  auto last_kept = crossings[0];
  double frame = 0.0;

  for (const impl::Microseconds crossing : crossings.subspan(1)) {
    // Round the gap to whole frames, skipping one that doesn't round cleanly
    const double gap_frames =
        static_cast<double>((crossing - last_kept).count()) / seed_us;
    const double gap = std::round(gap_frames);
    if (std::fabs(gap_frames - gap) > kMaxGapRoundingFrames) {
      continue;
    }

    // Keep it, as its distance from where the seed's line puts that frame
    frame += gap;
    last_kept = crossing;
    const auto elapsed = static_cast<double>((crossing - crossings[0]).count());
    *kept_end++ =
        FitPoint{.frame = frame, .from_seed_us = elapsed - frame * seed_us};
  }
  return {storage.begin(), kept_end};
}

/// The middle of the values, reordering them.
double MedianOf(std::span<double> values) {
  const auto middle = values.begin() + values.size() / 2;
  std::nth_element(values.begin(), middle, values.end());
  return *middle;
}

/// Returns the line of median slope and median intercept.
///
/// A minority of bad crossings can't pull it.
/// Empty when every point is on one frame.
std::optional<FitLine> MedianLine(std::span<const FitPoint> points) {
  // The slope between each pair of points on different frames
  auto slopes_end = median_scratch.begin();
  for (auto tail = points; !tail.empty(); tail = tail.subspan(1)) {
    const FitPoint& earlier = tail.front();
    for (const FitPoint& later : tail.subspan(1)) {
      if (later.frame != earlier.frame) {
        *slopes_end++ = (later.from_seed_us - earlier.from_seed_us) /
                        (later.frame - earlier.frame);
      }
    }
  }
  const std::span slopes(median_scratch.begin(), slopes_end);
  if (slopes.empty()) {
    return std::nullopt;
  }
  const double slope = MedianOf(slopes);

  // The intercept each point implies at that slope
  const auto intercepts = std::span(median_scratch).first(points.size());
  std::ranges::transform(points, intercepts.begin(),
                         [slope](const FitPoint& point) {
                           return point.from_seed_us - slope * point.frame;
                         });
  return FitLine{.slope = slope, .intercept = MedianOf(intercepts)};
}

}  // namespace

std::optional<RefreshFit> FitCrossings(
    std::span<const impl::Microseconds> crossings,
    impl::MicrosecondsF seed_period) {
  // Return early if bad input
  if (crossings.size() < kMinFitCrossings ||
      crossings.size() > kMaxFitCrossings || seed_period.count() <= 0.0) {
    return std::nullopt;
  }

  // Skipping can leave too few to fit
  std::array<FitPoint, kMaxFitCrossings> storage;
  const double seed_us = seed_period.count();
  const auto points = PointsOnFrames(crossings, seed_us, storage);
  if (points.size() < kMinFitCrossings) {
    return std::nullopt;
  }

  // Find the line a minority of bad crossings can't pull
  const auto median_line = MedianLine(points);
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
  for (const FitPoint& point : points) {
    if (std::fabs(median_line->ResidualOf(point)) > kMaxFitOffLine.count()) {
      continue;
    }
    if (used == 0.0) {
      first_frame = point.frame;
    }
    last_frame = point.frame;
    used += 1.0;
    sum_frame += point.frame;
    sum_from_seed += point.from_seed_us;
    sum_frame_sq += point.frame * point.frame;
    sum_frame_from_seed += point.frame * point.from_seed_us;
  }
  // The medians only stand for a line most of the crossings agree on.
  // A wrong Hz selection can leave a few on a line by chance.
  if (used < static_cast<double>(kMinFitCrossings) ||
      used * 2.0 <= static_cast<double>(crossings.size())) {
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
  for (const FitPoint& point : points) {
    const double resid = line.ResidualOf(point);
    if (std::fabs(median_line->ResidualOf(point)) <= kMaxFitOffLine.count()) {
      sum_resid_sq += resid * resid;
    }
  }
  const double resid_rms = std::sqrt(sum_resid_sq / (used - 2.0));

  RefreshFit fit;
  fit.period = impl::MicrosecondsF{seed_us + line.slope};
  fit.line_end =
      crossings[0] + std::chrono::round<impl::Microseconds>(impl::MicrosecondsF{
                         line.intercept + (seed_us + line.slope) * last_frame});
  fit.resid_rms = impl::MicrosecondsF{resid_rms};
  fit.period_se = impl::MicrosecondsF{resid_rms / std::sqrt(frame_spread)};
  fit.frames = static_cast<uint32_t>(last_frame - first_frame);
  fit.used = static_cast<uint32_t>(used);
  return fit;
}

void CrossingWindow::Note(impl::Microseconds cross_at) {
  // Once full, slide the rest down over the oldest
  if (count_ == crossings_.size()) {
    std::copy(crossings_.begin() + 1, crossings_.end(), crossings_.begin());
    --count_;
  }
  crossings_[count_++] = cross_at;
}

}  // namespace typing_latency_tester
