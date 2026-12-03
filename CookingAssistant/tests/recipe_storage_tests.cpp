#include "test_support.h"
#include "recipe_storage.h"
#include "user.h"

namespace {
Dish make_dish(const std::string& id, const std::string& name) {
    Dish dish;
    dish.id = id;
    dish.name = name;
    dish.category = "dinner";
    dish.cuisine = "Italian";
    dish.servings = 2;
    dish.total_nutrition = {450, 25, 15, 50};
    dish.nutrition_complete = true;
    Ingredient ingredient;
    ingredient.name = "tomato";
    ingredient.measure = "100 g";
    ingredient.weight_grams = 100;
    ingredient.nutrition_per_100g = {18, 0.9, 0.2, 3.9};
    ingredient.nutrition_for_amount = {18, 0.9, 0.2, 3.9};
    ingredient.nutrition_calculated = true;
    dish.ingredients.push_back(ingredient);
    return dish;
}
}

TEST_F(TemporaryDataDirectory, ReturnsEmptyLikedRecipesWhenFileIsMissing) {
    EXPECT_TRUE(RecipeStorage::load_liked_recipes().empty());
}

TEST_F(TemporaryDataDirectory, SavesAndLoadsLikedRecipe) {
    const Dish dish = make_dish("recipe-1", "Tomato Pasta");
    RecipeStorage::save_liked_recipe(dish);
    const auto loaded = RecipeStorage::load_liked_recipes();
    ASSERT_EQ(loaded.size(), 1u);
    EXPECT_EQ(loaded[0].id, "recipe-1");
    EXPECT_EQ(loaded[0].name, "Tomato Pasta");
    ASSERT_EQ(loaded[0].ingredients.size(), 1u);
    EXPECT_EQ(loaded[0].ingredients[0].name, "tomato");
    EXPECT_DOUBLE_EQ(loaded[0].total_nutrition.calories, 450);
}

TEST_F(TemporaryDataDirectory, DoesNotSaveDuplicateLikedRecipeById) {
    RecipeStorage::save_liked_recipe(make_dish("same-id", "First name"));
    RecipeStorage::save_liked_recipe(make_dish("same-id", "Second name"));
    EXPECT_EQ(RecipeStorage::load_liked_recipes().size(), 1u);
}

TEST_F(TemporaryDataDirectory, UsesNameToDetectDuplicateWhenIdsAreEmpty) {
    RecipeStorage::save_liked_recipe(make_dish("", "Same name"));
    RecipeStorage::save_liked_recipe(make_dish("", "Same name"));
    EXPECT_EQ(RecipeStorage::load_liked_recipes().size(), 1u);
}

TEST_F(TemporaryDataDirectory, MarksRecipeAsSeen) {
    RecipeStorage::mark_recipe_seen("recipe-2");
    const auto ids = RecipeStorage::load_seen_recipe_ids();
    EXPECT_EQ(ids.count("recipe-2"), 1u);
}

TEST_F(TemporaryDataDirectory, DoesNotAddDuplicateSeenId) {
    RecipeStorage::mark_recipe_seen("recipe-2");
    RecipeStorage::mark_recipe_seen("recipe-2");
    EXPECT_EQ(RecipeStorage::load_seen_recipe_ids().size(), 1u);
}

TEST_F(TemporaryDataDirectory, IgnoresEmptySeenId) {
    RecipeStorage::mark_recipe_seen("");
    EXPECT_TRUE(RecipeStorage::load_seen_recipe_ids().empty());
}

TEST_F(TemporaryDataDirectory, MarksMenuRecipeAsUsed) {
    RecipeStorage::mark_menu_recipe_used("recipe-3");
    EXPECT_EQ(RecipeStorage::load_menu_used_ids().count("recipe-3"), 1u);
}

TEST_F(TemporaryDataDirectory, DoesNotAddDuplicateMenuUsedId) {
    RecipeStorage::mark_menu_recipe_used("recipe-3");
    RecipeStorage::mark_menu_recipe_used("recipe-3");
    EXPECT_EQ(RecipeStorage::load_menu_used_ids().size(), 1u);
}

TEST_F(TemporaryDataDirectory, ResetsMenuUsedIds) {
    RecipeStorage::mark_menu_recipe_used("recipe-3");
    RecipeStorage::reset_menu_used_ids();
    EXPECT_TRUE(RecipeStorage::load_menu_used_ids().empty());
}

TEST_F(TemporaryDataDirectory, SavesAndLoadsFavoriteRecipe) {
    RecipeStorage::save_favorite_recipe(make_dish("favorite-1", "Soup"));
    const auto loaded = RecipeStorage::load_favorite_recipes();
    ASSERT_EQ(loaded.size(), 1u);
    EXPECT_EQ(loaded[0].id, "favorite-1");
    EXPECT_EQ(loaded[0].name, "Soup");
}

TEST_F(TemporaryDataDirectory, DoesNotSaveDuplicateFavoriteRecipe) {
    RecipeStorage::save_favorite_recipe(make_dish("favorite-1", "Soup"));
    RecipeStorage::save_favorite_recipe(make_dish("favorite-1", "Another name"));
    EXPECT_EQ(RecipeStorage::load_favorite_recipes().size(), 1u);
}

TEST_F(TemporaryDataDirectory, SavesAndLoadsFavoriteMenu) {
    const std::vector<Dish> menu = {
        make_dish("dish-1", "Soup"),
        make_dish("dish-2", "Salad")
    };
    ASSERT_TRUE(RecipeStorage::save_favorite_menu(menu));
    const auto loaded = RecipeStorage::load_favorite_menus();
    ASSERT_EQ(loaded.size(), 1u);
    ASSERT_EQ(loaded[0].size(), 2u);
    EXPECT_EQ(loaded[0][0].id, "dish-1");
    EXPECT_EQ(loaded[0][1].id, "dish-2");
}

TEST_F(TemporaryDataDirectory, RejectsEmptyFavoriteMenu) {
    EXPECT_FALSE(RecipeStorage::save_favorite_menu({}));
    EXPECT_TRUE(RecipeStorage::load_favorite_menus().empty());
}

TEST_F(TemporaryDataDirectory, DeletesFavoriteMenuByIndex) {
    ASSERT_TRUE(RecipeStorage::save_favorite_menu({make_dish("dish-1", "First")}));
    ASSERT_TRUE(RecipeStorage::save_favorite_menu({make_dish("dish-2", "Second")}));
    ASSERT_TRUE(RecipeStorage::delete_favorite_menu(0));
    const auto menus = RecipeStorage::load_favorite_menus();
    ASSERT_EQ(menus.size(), 1u);
    EXPECT_EQ(menus[0][0].id, "dish-2");
}

TEST_F(TemporaryDataDirectory, ReturnsFalseForOutOfRangeFavoriteMenuIndex) {
    RecipeStorage::save_favorite_menu({make_dish("dish-1", "First")});
    EXPECT_FALSE(RecipeStorage::delete_favorite_menu(5));
}

TEST_F(TemporaryDataDirectory, LikesRecipeThroughPublicHelper) {
    RecipeStorage::like_recipe(make_dish("liked", "Liked dish"));
    EXPECT_EQ(RecipeStorage::load_liked_recipes().size(), 1u);
}

TEST_F(TemporaryDataDirectory, DislikesRecipeById) {
    User user;
    RecipeStorage::dislike_recipe(make_dish("disliked", "Dish"), user);
    ASSERT_EQ(user.disliked_dishes.size(), 1u);
    EXPECT_EQ(user.disliked_dishes[0], "disliked");
}

TEST_F(TemporaryDataDirectory, DoesNotAddDuplicateDislikedDish) {
    User user;
    const Dish dish = make_dish("disliked", "Dish");
    RecipeStorage::dislike_recipe(dish, user);
    RecipeStorage::dislike_recipe(dish, user);
    EXPECT_EQ(user.disliked_dishes.size(), 1u);
}

TEST_F(TemporaryDataDirectory, UsesDishNameWhenIdIsEmptyForDislike) {
    User user;
    RecipeStorage::dislike_recipe(make_dish("", "Dish without id"), user);
    ASSERT_EQ(user.disliked_dishes.size(), 1u);
    EXPECT_EQ(user.disliked_dishes[0], "Dish without id");
}

TEST_F(TemporaryDataDirectory, IgnoresDishWithoutIdAndNameForDislike) {
    User user;
    RecipeStorage::dislike_recipe(Dish{}, user);
    EXPECT_TRUE(user.disliked_dishes.empty());
}

TEST_F(TemporaryDataDirectory, DeletesAllRecipeAndFavoriteData) {
    RecipeStorage::save_liked_recipe(make_dish("liked", "Liked"));
    RecipeStorage::save_favorite_recipe(make_dish("favorite", "Favorite"));
    EXPECT_TRUE(RecipeStorage::delete_all_data());
    EXPECT_FALSE(std::filesystem::exists(directory / "local_recipes.json"));
    EXPECT_FALSE(std::filesystem::exists(directory / "favorites.json"));
}
