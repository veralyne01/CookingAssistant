#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "file_utils.h"
#include "nutrition_check.h"
#include "profile_manager.h"
#include "recipe_storage.h"
#include "sqlmanager.h"
#include "test_framework.h"

namespace fs = std::filesystem;

namespace {

std::string read(const fs::path& path) {
  std::ifstream file(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(file), {}};
}

}  // namespace

TEST(atomic_write_replaces_file) {
  const fs::path path = FileUtils::data_path("a.txt");
  CHECK(FileUtils::write_file_atomic(path, "old"));
  CHECK(FileUtils::write_file_atomic(path, "new"));
  CHECK(read(path) == "new");
  fs::path temporary = path;
  temporary += ".tmp";
  CHECK(!fs::exists(temporary));
}

TEST(atomic_write_failure_keeps_old_file) {
  const fs::path path = FileUtils::data_path("a.txt");
  CHECK(FileUtils::write_file_atomic(path, "old"));
  fs::create_directory(FileUtils::data_path("a.txt.tmp"));  // мешает записи
  CHECK(!FileUtils::write_file_atomic(path, "new"));
  CHECK(read(path) == "old");
}

TEST(data_dir_is_found_near_executable) {
  const fs::path root = FileUtils::data_path("release");
  fs::create_directories(root / "x64" / "Release");
  fs::create_directories(root / "elsewhere");
  FileUtils::write_file_atomic(root / "meal_rules.json", "{}");
  CHECK(FileUtils::find_base_dir(root / "elsewhere", root / "x64" / "Release") ==
        root);
  CHECK(FileUtils::find_base_dir(root, root / "elsewhere") == root);
}

TEST(saved_menus_save_load_delete) {
  Dish first;
  first.id = "1";
  first.name = "First";
  Dish second;
  second.id = "2";
  second.name = "Second";
  CHECK(!RecipeStorage::save_favorite_menu({}));
  CHECK(RecipeStorage::save_favorite_menu({first}));
  CHECK(RecipeStorage::save_favorite_menu({second}));
  CHECK(!RecipeStorage::delete_favorite_menu(5));
  CHECK(RecipeStorage::delete_favorite_menu(0));
  const auto menus = RecipeStorage::load_favorite_menus();
  CHECK(menus.size() == 1);
  CHECK(menus.size() == 1 && menus[0][0].name == "Second");
}

TEST(reset_deletes_all_data) {
  User user;
  user.name = "Test";
  ProfileManager::save_user_to_file(user);
  RecipeStorage::mark_recipe_seen("1");
  CHECK(ProfileManager::delete_profile());
  CHECK(RecipeStorage::delete_all_data());
  CHECK(!fs::exists(FileUtils::data_path("profile.json")));
  CHECK(RecipeStorage::load_seen_recipe_ids().empty());
}

TEST(local_database_gives_nutrients) {
  std::vector<Ingredient> ingredients(1);
  ingredients[0].name = "butter";
  ingredients[0].weight_grams = 100.0;
  SQLManager::fill_nutrients(ingredients);
  CHECK(ingredients[0].nutrition_calculated);
  CHECK(ingredients[0].nutrition_for_amount.calories > 600);
}

TEST(calorie_check_finds_problems) {
  Dish dish;
  dish.nutrition_complete = true;
  dish.total_nutrition = {500, 25, 20, 55};  // 4*25 + 9*20 + 4*55 = 500
  CHECK(NutritionCheck::find_problems(dish).empty());
  dish.total_nutrition.calories = 1200;
  CHECK(!NutritionCheck::find_problems(dish).empty());
  dish.total_nutrition = {};
  CHECK(!NutritionCheck::find_problems(dish).empty());
}
