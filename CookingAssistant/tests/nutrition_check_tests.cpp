#include "test_support.h"
#include "nutrition_check.h"

#include <algorithm>

TEST(NutritionCheckTests, AcceptsCompletePlausibleNutrition) {
    Dish dish;
    dish.nutrition_complete = true;
    dish.total_nutrition = {116, 10, 4, 10};
    EXPECT_TRUE(NutritionCheck::find_problems(dish).empty());
}

TEST(NutritionCheckTests, ReportsIncompleteNutrition) {
    Dish dish;
    dish.nutrition_complete = false;
    dish.total_nutrition = {500, 20, 10, 50};
    const auto problems = NutritionCheck::find_problems(dish);
    ASSERT_FALSE(problems.empty());
    EXPECT_EQ(problems.front(), "some ingredients were not calculated");
}

TEST(NutritionCheckTests, ReportsNegativeCalories) {
    Dish dish;
    dish.nutrition_complete = true;
    dish.total_nutrition = {-10, 0, 0, 0};
    const auto problems = NutritionCheck::find_problems(dish);
    ASSERT_EQ(problems.size(), 1u);
    EXPECT_EQ(problems.front(), "negative nutrition value");
}

TEST(NutritionCheckTests, ReportsNegativeProtein) {
    Dish dish;
    dish.nutrition_complete = true;
    dish.total_nutrition = {200, -1, 0, 0};
    const auto problems = NutritionCheck::find_problems(dish);
    EXPECT_EQ(problems.front(), "negative nutrition value");
}

TEST(NutritionCheckTests, ReportsSuspiciouslyLowCalories) {
    Dish dish;
    dish.nutrition_complete = true;
    dish.total_nutrition = {20, 0, 0, 0};
    const auto problems = NutritionCheck::find_problems(dish);
    EXPECT_NE(std::find(problems.begin(), problems.end(), "calories are suspiciously low"), problems.end());
}

TEST(NutritionCheckTests, ReportsSuspiciouslyHighCalories) {
    Dish dish;
    dish.nutrition_complete = true;
    dish.total_nutrition = {7000, 0, 0, 0};
    const auto problems = NutritionCheck::find_problems(dish);
    EXPECT_NE(std::find(problems.begin(), problems.end(), "calories are suspiciously high"), problems.end());
}

TEST(NutritionCheckTests, ReportsMacroCalorieMismatch) {
    Dish dish;
    dish.nutrition_complete = true;
    dish.total_nutrition = {500, 0, 0, 0};
    const auto problems = NutritionCheck::find_problems(dish);
    EXPECT_NE(std::find(problems.begin(), problems.end(), "calories do not agree with proteins, fats and carbs"), problems.end());
}

TEST(NutritionCheckTests, DoesNotReportMacroMismatchWithinTolerance) {
    Dish dish;
    dish.nutrition_complete = true;
    dish.total_nutrition = {100, 10, 4, 10};
    const auto problems = NutritionCheck::find_problems(dish);
    EXPECT_EQ(std::find(problems.begin(), problems.end(), "calories do not agree with proteins, fats and carbs"), problems.end());
}

TEST(NutritionCheckTests, NegativeValueStopsFurtherChecks) {
    Dish dish;
    dish.nutrition_complete = true;
    dish.total_nutrition = {-1, 100, 100, 100};
    const auto problems = NutritionCheck::find_problems(dish);
    ASSERT_EQ(problems.size(), 1u);
    EXPECT_EQ(problems[0], "negative nutrition value");
}
