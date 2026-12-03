#include <algorithm>
#include <string>
#include <vector>

#include "Auxiliary.h"
#include "allergens.h"
#include "picker.h"
#include "test_framework.h"
#include "user.h"

namespace {

// Все ключевые слова группы из настоящего meal_rules.json.
std::vector<std::string> group(const char* id) {
  const json rules = Auxiliary::load_json("meal_rules.json");
  for (const json& item : rules.at("categories")) {
    if (item.at("id").get<std::string>() == id) {
      return item.at("keywords").get<std::vector<std::string>>();
    }
  }
  return {};
}

bool in_group(const char* id, const char* ingredient) {
  const std::vector<std::string> keywords = group(id);
  return std::any_of(keywords.begin(), keywords.end(),
                     [ingredient](const std::string& keyword) {
                       return Allergens::matches(ingredient, keyword);
                     });
}

}  // namespace

TEST(allergen_groups_exist_in_rules) {
  for (const char* id : {"tree_nuts", "peanuts", "dairy", "eggs", "gluten",
                         "seafood", "soy", "chicken"}) {
    CHECK(!group(id).empty());
  }
}

TEST(allergens_are_found) {
  CHECK(in_group("gluten", "Flour"));
  CHECK(in_group("gluten", "Dark Beer"));
  CHECK(in_group("gluten", "Soy Sauce"));
  CHECK(in_group("seafood", "Anchovies"));
  CHECK(in_group("seafood", "Worcestershire Sauce"));
  CHECK(in_group("eggs", "Egg Yolks"));
  CHECK(in_group("dairy", "Butter"));
  CHECK(in_group("tree_nuts", "Ground Almonds"));
  CHECK(in_group("tree_nuts", "Marzipan"));
  CHECK(in_group("peanuts", "Peanut Butter"));
  CHECK(in_group("dairy", "Parmigiano-Reggiano"));
  CHECK(in_group("tree_nuts", "Hazlenuts"));
}

TEST(allergens_false_positives_are_skipped) {
  CHECK(!in_group("eggs", "Eggplant"));
  CHECK(!in_group("eggs", "Parmigiano-Reggiano"));
  CHECK(!in_group("gluten", "Gingerbread Spice"));
  CHECK(!in_group("dairy", "Coconut Milk"));
  CHECK(!in_group("dairy", "Peanut Butter"));
  CHECK(!in_group("dairy", "Butternut Squash"));
  CHECK(!in_group("gluten", "Rice Flour"));
  CHECK(!in_group("gluten", "Buckwheat"));
  CHECK(!in_group("gluten", "Rice Noodles"));
}

TEST(dish_with_allergen_is_removed) {
  User user;
  user.allergens = group("gluten");
  Dish waffle;
  waffle.name = "Waffles";
  waffle.ingredients.resize(1);
  waffle.ingredients[0].name = "Flour";
  Dish rice;
  rice.name = "Rice";
  rice.ingredients.resize(1);
  rice.ingredients[0].name = "Rice";
  const std::vector<Dish> safe = Picker::remove_allergens({waffle, rice}, user);
  CHECK(safe.size() == 1);
  CHECK(!safe.empty() && safe[0].name == "Rice");
}
