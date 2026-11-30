#include "user.h"

#include <algorithm>
#include <cmath>

#include "enums.h"
#include "app_limits.h"

double User::count_appr_calories(const User& user) {
  double result = 10.0 * user.weight + 6.25 * user.height * 100.0 -
                  5.0 * user.age + 5.0;
  if (user.gender == "female") {
    result -= 166.0;
  }
  return result * choose_coef(user.activity_level);
}

double User::choose_coef(const std::string& level) {
  const auto iterator = Values::activity_coefficients.find(level);
  return iterator == Values::activity_coefficients.end() ? 0.0
                                                         : iterator->second;
}

double User::count_target_calories(const User& user) {
  const double calories = count_appr_calories(user);
  if (calories <= 0.0 || user.weight <= 0.0 || user.height <= 0.0 ||
      user.age <= 0) {
    return 0.0;  // профиль заполнен не полностью
  }
  double target = calories;
  if (user.target == "weight_loss") {
    target = 0.85 * calories;
  } else if (user.target == "weight_gain") {
    target = 1.15 * calories;
  }
  return std::clamp(std::round(target),
                    static_cast<double>(min_calories(user)),
                    static_cast<double>(Limits::kMaxCalories));
}

int User::min_calories(const User& user) {
  return user.gender == "female" ? Limits::kMinCaloriesFemale
                                 : Limits::kMinCaloriesMale;
}
