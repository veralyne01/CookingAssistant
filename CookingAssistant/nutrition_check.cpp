#include "nutrition_check.h"

#include <algorithm>
#include <cmath>

namespace NutritionCheck {
namespace {

// Значения для всего рецепта: TheMealDB не сообщает число порций.
constexpr double kMinDishCalories = 50.0;
constexpr double kMaxDishCalories = 6000.0;
// Допустимое расхождение с оценкой 4*Б + 9*Ж + 4*У. Клетчатка и алкоголь
// дают расхождения, поэтому допуск широкий.
constexpr double kMacroTolerance = 0.25;

}  // namespace

std::vector<std::string> find_problems(const Dish& dish) {
  std::vector<std::string> problems;
  const Nutrition& total = dish.total_nutrition;

  if (!dish.nutrition_complete) {
    problems.push_back("some ingredients were not calculated");
  }
  if (total.calories < 0 || total.proteins < 0 || total.fats < 0 ||
      total.carbohydrates < 0) {
    problems.push_back("negative nutrition value");
    return problems;
  }
  if (total.calories < kMinDishCalories) {
    problems.push_back("calories are suspiciously low");
  } else if (total.calories > kMaxDishCalories) {
    problems.push_back("calories are suspiciously high");
  }
  const double estimate = 4.0 * total.proteins + 9.0 * total.fats +
                          4.0 * total.carbohydrates;
  const double scale = std::max(total.calories, estimate);
  if (scale >= kMinDishCalories &&
      std::abs(total.calories - estimate) > kMacroTolerance * scale) {
    problems.push_back("calories do not agree with proteins, fats and carbs");
  }
  return problems;
}

}  // namespace NutritionCheck
