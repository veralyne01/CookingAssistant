#include "test_support.h"
#include "Reasoner.h"

TEST_F(TemporaryDataDirectory, ScoresDishThatMatchesMealAndUserPreferences) {
    write_text("meal_rules.json",
        R"({"groups":[{"weights":{"breakfast":1.0},"keywords":["oat"]}]})");

    Dish dish;
    dish.category = "breakfast";
    dish.total_nutrition.calories = 600;
    Ingredient ingredient;
    ingredient.name = "oat flakes";
    dish.ingredients.push_back(ingredient);

    User user;
    user.calorie_norm = 2000;
    user.liked_products = {"oat"};

    EXPECT_NEAR(Reasoner::total_compliance(dish, user, "breakfast"), 0.90, 1e-9);
}

TEST_F(TemporaryDataDirectory, GivesNoMealOrPreferenceScoreWhenNothingMatches) {
    write_text("meal_rules.json",
        R"({"groups":[{"weights":{"breakfast":1.0},"keywords":["oat"]}]})");

    Dish dish;
    dish.category = "breakfast";
    dish.total_nutrition.calories = 600;
    Ingredient ingredient;
    ingredient.name = "tomato";
    dish.ingredients.push_back(ingredient);

    User user;
    user.calorie_norm = 2000;

    EXPECT_NEAR(Reasoner::total_compliance(dish, user, "breakfast"), 0.35, 1e-9);
}
