#include <algorithm>
#include <array>
#include <cmath>

#include "test_framework.h"

// Проверка ручного расчёта из docs/manual_scoring.md.
namespace {

constexpr int kDishes = 5;
constexpr int kCriteria = 4;
using Table = std::array<std::array<double, kCriteria>, kDishes>;

// Отклонение калорий (меньше лучше), предпочтения, приём пищи, кухня.
const Table kRaw = {{{50, 0.50, 0.73, 31.9},
                     {200, 1.00, 0.40, 19.1},
                     {20, 0.00, 0.60, 46.8},
                     {120, 0.50, 0.80, 17.0},
                     {300, -0.50, 0.20, 2.1}}};
const std::array<bool, kCriteria> kIsCost = {true, false, false, false};
const std::array<double, kCriteria> kWeights = {0.35, 0.40, 0.15, 0.10};

}  // namespace

TEST(manual_scoring_matches) {
  const std::array<double, kDishes> expected_sum = {0.7783, 0.6130, 0.6833,
                                                    0.6750, 0.0000};
  const std::array<double, kDishes> expected_distance = {0.2482, 0.4997,
                                                         0.4410, 0.3654,
                                                         1.0000};
  std::array<double, kDishes> sum{};
  std::array<double, kDishes> squared{};
  for (int c = 0; c < kCriteria; ++c) {
    double low = kRaw[0][c];
    double high = kRaw[0][c];
    for (const auto& row : kRaw) {
      low = std::min(low, row[c]);
      high = std::max(high, row[c]);
    }
    for (int d = 0; d < kDishes; ++d) {
      double value = (kRaw[d][c] - low) / (high - low);
      if (kIsCost[c]) value = 1.0 - value;
      sum[d] += kWeights[c] * value;
      squared[d] += kWeights[c] * (1.0 - value) * (1.0 - value);
    }
  }
  for (int d = 0; d < kDishes; ++d) {
    CHECK_NEAR(sum[d], expected_sum[d], 5e-4);
    CHECK_NEAR(std::sqrt(squared[d]), expected_distance[d], 5e-4);
  }
}
