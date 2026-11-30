#pragma once

#include <functional>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

#include "dishes.h"
#include "meal_db_search.h"

class User;

namespace Picker {

extern const std::vector<std::string> BREAKFAST_KEYWORDS;
extern const std::vector<std::string> LUNCH_KEYWORDS;
extern const std::vector<std::string> DINNER_KEYWORDS;
extern const std::vector<std::string> SNACK_KEYWORDS;

struct ScoredDish {
  Dish dish;
  double parameter = 0.0;
};

// Внешние источники подбора. В тестах заменяются подставными данными.
struct Sources {
  std::function<MealDB::SearchResult(const std::string&)> search;
  std::function<void(Dish&)> calculate;
};
void set_sources(Sources sources);
void reset_sources();

struct Selection {
  std::optional<Dish> dish;
  // Не Ok и dish пуст: подбор не удался из-за сети, а не из-за ограничений.
  Http::NetStatus network = Http::NetStatus::Ok;
};

struct DailyMenu {
  std::vector<std::optional<Dish>> dishes;
  Http::NetStatus network = Http::NetStatus::Ok;
};

std::vector<Dish> remove_allergens(const std::vector<Dish>& dishes,
                                   const User& user);
std::vector<Dish> find_candidates(const User& user,
                                  const std::string& category,
                                  bool include_local = true,
                                  const std::unordered_set<std::string>& used_ids = {},
                                  Http::NetStatus* network = nullptr);
std::vector<ScoredDish> get_scored_candidates(const std::vector<Dish>& dishes,
                                               const User& user,
                                               const std::string& category);
std::vector<ScoredDish> sort_candidates(std::vector<ScoredDish> dishes);
Selection find_suitable_dish(
    User& user, const std::string& category, bool include_local = true,
    const std::unordered_set<std::string>& used_ids = {});
DailyMenu suggest_daily_menu(
    User& user, std::unordered_set<std::string>* used_ids = nullptr);

}
