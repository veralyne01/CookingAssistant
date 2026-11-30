#include "app_limits.h"
#include "test_framework.h"
#include "user.h"

namespace {

User make_user(const char* gender, double weight, double height, int age,
               const char* activity, const char* target) {
  User user;
  user.gender = gender;
  user.weight = weight;
  user.height = height;
  user.age = age;
  user.activity_level = activity;
  user.target = target;
  return user;
}

}  // namespace

// Миффлин: 10*80 + 6.25*180 - 5*30 + 5 = 1780
TEST(calories_male_maintenance) {
  const User user =
      make_user("male", 80, 1.8, 30, "no_activity", "maintenance");
  CHECK_NEAR(User::count_appr_calories(user), 1780 * 1.2, 1e-6);
  CHECK_NEAR(User::count_target_calories(user), 2136, 0);
}

// 10*60 + 6.25*165 - 5*25 - 161 = 1345.25
TEST(calories_female_formula) {
  const User user =
      make_user("female", 60, 1.65, 25, "light_exertion", "weight_gain");
  CHECK_NEAR(User::count_appr_calories(user), 1345.25 * 1.375, 1e-6);
  CHECK_NEAR(User::count_target_calories(user), 2127, 0);
}

TEST(calories_have_lower_bound) {
  const User woman =
      make_user("female", 40, 1.5, 60, "no_activity", "weight_loss");
  CHECK_NEAR(User::count_target_calories(woman), Limits::kMinCaloriesFemale, 0);
  const User man = make_user("male", 45, 1.5, 70, "no_activity", "weight_loss");
  CHECK_NEAR(User::count_target_calories(man), Limits::kMinCaloriesMale, 0);
}

TEST(calories_incomplete_profile) {
  CHECK_NEAR(User::count_target_calories(User{}), 0, 0);
}
