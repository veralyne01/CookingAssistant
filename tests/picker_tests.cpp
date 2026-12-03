#include <string>

#include "meal_db_search.h"
#include "picker.h"
#include "recipe_storage.h"
#include "test_framework.h"
#include "user.h"

namespace {

using Http::NetStatus;

Dish make_dish(const char* id, const char* ingredient) {
  Dish dish;
  dish.id = id;
  dish.name = std::string("Dish ") + id;
  dish.ingredients.resize(1);
  dish.ingredients[0].name = ingredient;
  return dish;
}

// Подставные источники вместо сети; восстанавливаются в конце теста.
struct FakeSources {
  int calls = 0;
  FakeSources(MealDB::SearchResult answer) {
    Picker::set_sources({[this, answer](const std::string&) {
                           ++calls;
                           return answer;
                         },
                         [](Dish& dish) {
                           dish.total_nutrition.calories = 500;
                         }});
  }
  ~FakeSources() { Picker::reset_sources(); }
};

}  // namespace

TEST(selection_returns_dish_from_source) {
  FakeSources fake({NetStatus::Ok, {make_dish("1", "Rice")}});
  User user;
  const Picker::Selection result =
      Picker::find_suitable_dish(user, "lunch", false);
  CHECK(result.dish.has_value());
  CHECK(result.network == NetStatus::Ok);
  CHECK(result.dish.has_value() && result.dish->category == "lunch");
}

TEST(selection_no_suitable_dishes_is_not_network_error) {
  FakeSources fake({NetStatus::Ok, {make_dish("1", "Peanuts")}});
  User user;
  user.allergens = {"peanut"};
  const Picker::Selection result =
      Picker::find_suitable_dish(user, "lunch", false);
  CHECK(!result.dish.has_value());
  CHECK(result.network == NetStatus::Ok);
}

TEST(selection_reports_no_connection_and_stops) {
  FakeSources fake({NetStatus::NoConnection, {}});
  User user;
  const Picker::Selection result =
      Picker::find_suitable_dish(user, "lunch", false);
  CHECK(!result.dish.has_value());
  CHECK(result.network == NetStatus::NoConnection);
  CHECK(fake.calls == 1);
}

TEST(selection_skips_disliked_and_seen) {
  FakeSources fake(
      {NetStatus::Ok, {make_dish("1", "Rice"), make_dish("2", "Rice")}});
  User user;
  user.disliked_dishes = {"Dish 1"};
  RecipeStorage::mark_recipe_seen("2");
  CHECK(!Picker::find_suitable_dish(user, "lunch", false).dish.has_value());
}

TEST(offline_menu_uses_saved_recipes) {
  Dish saved = make_dish("7", "Rice");
  saved.category = "lunch";
  RecipeStorage::save_liked_recipe(saved);
  FakeSources fake({NetStatus::NoConnection, {}});
  User user;
  const Picker::DailyMenu menu = Picker::suggest_daily_menu(user);
  CHECK(menu.network == NetStatus::NoConnection);
  CHECK(menu.dishes.size() == 4);
  CHECK(menu.dishes.size() == 4 && menu.dishes[1].has_value());
}

TEST(sorting_puts_best_first) {
  const auto sorted = Picker::sort_candidates(
      {{make_dish("a", "x"), 0.1}, {make_dish("b", "x"), 0.9}});
  CHECK(sorted[0].dish.id == "b");
}

TEST(search_response_parsing) {
  using MealDB::parse_search_response;
  CHECK(parse_search_response({0, ""}).status == NetStatus::NoConnection);
  CHECK(parse_search_response({429, ""}).status == NetStatus::RateLimited);
  CHECK(parse_search_response({500, ""}).status == NetStatus::ServerError);
  CHECK(parse_search_response({200, "<html>"}).status ==
        NetStatus::BadResponse);
  CHECK(parse_search_response({200, "{}"}).status == NetStatus::BadResponse);
  const auto empty = parse_search_response({200, "{\"meals\":null}"});
  CHECK(empty.status == NetStatus::Ok);
  CHECK(empty.dishes.empty());
  const auto one = parse_search_response(
      {200,
       "{\"meals\":[{\"idMeal\":\"5\",\"strMeal\":\"Soup\","
       "\"strIngredient1\":\"Water\",\"strMeasure1\":\"1 l\"}]}"});
  CHECK(one.dishes.size() == 1);
  CHECK(one.dishes.size() == 1 && one.dishes[0].ingredients.size() == 1);
}

TEST(retries_only_temporary_errors) {
  int calls = 0;
  const auto flaky = Http::with_retries(
      [&] { return Http::Response{++calls < 3 ? 503 : 200, "ok"}; }, 3, 0);
  CHECK(flaky.status == 200);
  CHECK(calls == 3);
  calls = 0;
  Http::with_retries([&] { ++calls; return Http::Response{404, ""}; }, 3, 0);
  CHECK(calls == 1);
  calls = 0;
  Http::with_retries([&] { ++calls; return Http::Response{}; }, 3, 0);
  CHECK(calls == 3);
}
