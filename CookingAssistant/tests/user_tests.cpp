#include "test_support.h"
#include "user.h"
#include "app_limits.h"

#include <cmath>

TEST(UserTests, ChoosesCoefficientForKnownActivityLevel) {
    EXPECT_DOUBLE_EQ(User::choose_coef("no_activity"), 1.2);
    EXPECT_DOUBLE_EQ(User::choose_coef("regular_workouts"), 1.55);
    EXPECT_DOUBLE_EQ(User::choose_coef("hard_work"), 1.9);
}

TEST(UserTests, UnknownActivityLevelHasZeroCoefficient) {
    EXPECT_DOUBLE_EQ(User::choose_coef("unknown"), 0.0);
}

TEST(UserTests, CalculatesMaleBaseCalories) {
    User user;
    user.weight = 70;
    user.height = 1.75;
    user.age = 25;
    user.gender = "male";
    user.activity_level = "no_activity";

    EXPECT_NEAR(User::count_appr_calories(user), (700 + 1093.75 - 125 + 5) * 1.2, 1e-9);
}

TEST(UserTests, CalculatesFemaleBaseCalories) {
    User user;
    user.weight = 60;
    user.height = 1.65;
    user.age = 30;
    user.gender = "female";
    user.activity_level = "no_activity";

    EXPECT_NEAR(User::count_appr_calories(user), (600 + 1031.25 - 150 + 5 - 166) * 1.2, 1e-9);
}

TEST(UserTests, ReturnsZeroForIncompleteProfile) {
    User user;
    user.weight = 70;
    user.height = 1.75;
    user.age = 25;
    user.gender = "male";
    user.activity_level = "no_activity";

    user.weight = 0;
    EXPECT_DOUBLE_EQ(User::count_target_calories(user), 0);
}

TEST(UserTests, ReturnsZeroForNonPositiveHeight) {
    User user;
    user.weight = 70;
    user.height = 0;
    user.age = 25;
    user.gender = "male";
    user.activity_level = "no_activity";
    EXPECT_DOUBLE_EQ(User::count_target_calories(user), 0);
}

TEST(UserTests, ReturnsZeroForNonPositiveAge) {
    User user;
    user.weight = 70;
    user.height = 1.75;
    user.age = 0;
    user.gender = "male";
    user.activity_level = "no_activity";
    EXPECT_DOUBLE_EQ(User::count_target_calories(user), 0);
}

TEST(UserTests, AppliesWeightLossTarget) {
    User user;
    user.weight = 70;
    user.height = 1.75;
    user.age = 25;
    user.gender = "male";
    user.activity_level = "no_activity";
    user.target = "weight_loss";

    const double expected = std::round(User::count_appr_calories(user) * 0.85);
    EXPECT_DOUBLE_EQ(User::count_target_calories(user), expected);
}

TEST(UserTests, AppliesWeightGainTarget) {
    User user;
    user.weight = 70;
    user.height = 1.75;
    user.age = 25;
    user.gender = "male";
    user.activity_level = "no_activity";
    user.target = "weight_gain";

    const double expected = std::round(User::count_appr_calories(user) * 1.15);
    EXPECT_DOUBLE_EQ(User::count_target_calories(user), expected);
}

TEST(UserTests, MaintenanceKeepsBaseCalories) {
    User user;
    user.weight = 70;
    user.height = 1.75;
    user.age = 25;
    user.gender = "male";
    user.activity_level = "no_activity";
    user.target = "maintenance";

    EXPECT_DOUBLE_EQ(User::count_target_calories(user), std::round(User::count_appr_calories(user)));
}

TEST(UserTests, AppliesFemaleMinimumCalories) {
    User user;
    user.weight = 40;
    user.height = 1.50;
    user.age = 80;
    user.gender = "female";
    user.activity_level = "no_activity";
    user.target = "weight_loss";

    EXPECT_DOUBLE_EQ(User::count_target_calories(user), Limits::kMinCaloriesFemale);
}

TEST(UserTests, AppliesMaleMinimumCalories) {
    User user;
    user.weight = 45;
    user.height = 1.50;
    user.age = 80;
    user.gender = "male";
    user.activity_level = "no_activity";
    user.target = "weight_loss";

    EXPECT_DOUBLE_EQ(User::count_target_calories(user), Limits::kMinCaloriesMale);
}

TEST(UserTests, AppliesMaximumCalories) {
    User user;
    user.weight = 250;
    user.height = 2.1;
    user.age = 20;
    user.gender = "male";
    user.activity_level = "hard_work";
    user.target = "weight_gain";

    EXPECT_DOUBLE_EQ(User::count_target_calories(user), Limits::kMaxCalories);
}

TEST(UserTests, UnknownTargetUsesMaintenanceCalories) {
    User user;
    user.weight = 70;
    user.height = 1.75;
    user.age = 25;
    user.gender = "male";
    user.activity_level = "no_activity";
    user.target = "unexpected";

    EXPECT_DOUBLE_EQ(User::count_target_calories(user), std::round(User::count_appr_calories(user)));
}
