#include "test_support.h"
#include "nutrition_calculator.h"

#include <cmath>

TEST(NutritionCalculatorTests, CalculatesIngredientForOneHundredGrams) {
    const Nutrition per100{250, 12, 8, 30};
    const Nutrition result = NutritionCalculator::calculate_ingredient(100, per100);
    EXPECT_DOUBLE_EQ(result.calories, 250);
    EXPECT_DOUBLE_EQ(result.proteins, 12);
    EXPECT_DOUBLE_EQ(result.fats, 8);
    EXPECT_DOUBLE_EQ(result.carbohydrates, 30);
}

TEST(NutritionCalculatorTests, ScalesNutritionForHalfPortion) {
    const Nutrition result = NutritionCalculator::calculate_ingredient(50, {200, 10, 6, 24});
    EXPECT_DOUBLE_EQ(result.calories, 100);
    EXPECT_DOUBLE_EQ(result.proteins, 5);
    EXPECT_DOUBLE_EQ(result.fats, 3);
    EXPECT_DOUBLE_EQ(result.carbohydrates, 12);
}

TEST(NutritionCalculatorTests, ScalesNutritionForTwoHundredGrams) {
    const Nutrition result = NutritionCalculator::calculate_ingredient(200, {90, 3, 2, 15});
    EXPECT_DOUBLE_EQ(result.calories, 180);
    EXPECT_DOUBLE_EQ(result.proteins, 6);
    EXPECT_DOUBLE_EQ(result.fats, 4);
    EXPECT_DOUBLE_EQ(result.carbohydrates, 30);
}

TEST(NutritionCalculatorTests, ZeroWeightProducesZeroNutrition) {
    const Nutrition result = NutritionCalculator::calculate_ingredient(0, {100, 10, 5, 20});
    EXPECT_DOUBLE_EQ(result.calories, 0);
    EXPECT_DOUBLE_EQ(result.proteins, 0);
    EXPECT_DOUBLE_EQ(result.fats, 0);
    EXPECT_DOUBLE_EQ(result.carbohydrates, 0);
}

TEST(NutritionCalculatorTests, EmptyIngredientListProducesZeroTotal) {
    const Nutrition result = NutritionCalculator::calculate_total({});
    EXPECT_DOUBLE_EQ(result.calories, 0);
    EXPECT_DOUBLE_EQ(result.proteins, 0);
    EXPECT_DOUBLE_EQ(result.fats, 0);
    EXPECT_DOUBLE_EQ(result.carbohydrates, 0);
}

TEST(NutritionCalculatorTests, SumsOnlyCalculatedIngredients) {
    Ingredient first;
    first.nutrition_calculated = true;
    first.nutrition_for_amount = {120, 10, 4, 15};
    Ingredient second;
    second.nutrition_calculated = false;
    second.nutrition_for_amount = {900, 90, 90, 90};
    Ingredient third;
    third.nutrition_calculated = true;
    third.nutrition_for_amount = {80, 5, 3, 10};

    const Nutrition result = NutritionCalculator::calculate_total({first, second, third});
    EXPECT_DOUBLE_EQ(result.calories, 200);
    EXPECT_DOUBLE_EQ(result.proteins, 15);
    EXPECT_DOUBLE_EQ(result.fats, 7);
    EXPECT_DOUBLE_EQ(result.carbohydrates, 25);
}

TEST(NutritionCalculatorTests, CalculatesDishAndMarksNutritionComplete) {
    Dish dish;
    Ingredient ingredient;
    ingredient.weight_grams = 100;
    ingredient.nutrition_calculated = true;
    ingredient.nutrition_for_amount = {150, 8, 5, 20};
    dish.ingredients.push_back(ingredient);

    NutritionCalculator::calculate_dish(dish);

    EXPECT_TRUE(dish.nutrition_complete);
    EXPECT_DOUBLE_EQ(dish.total_nutrition.calories, 150);
}

TEST(NutritionCalculatorTests, MarksDishIncompleteWhenIngredientWeightIsUnknown) {
    Dish dish;
    Ingredient ingredient;
    ingredient.nutrition_calculated = true;
    dish.ingredients.push_back(ingredient);

    NutritionCalculator::calculate_dish(dish);

    EXPECT_FALSE(dish.nutrition_complete);
}

TEST(NutritionCalculatorTests, MarksDishIncompleteWhenIngredientNutritionIsUnknown) {
    Dish dish;
    Ingredient ingredient;
    ingredient.weight_grams = 100;
    ingredient.nutrition_calculated = false;
    dish.ingredients.push_back(ingredient);

    NutritionCalculator::calculate_dish(dish);

    EXPECT_FALSE(dish.nutrition_complete);
}
