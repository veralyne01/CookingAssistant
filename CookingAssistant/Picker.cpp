#include "picker.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <unordered_map>
#include <utility>

#include "Auxiliary.h"
#include "meal_db_search.h"
#include "food_data_central.h"
#include "Reasoner.h"
#include "recipe_storage.h"
#include "allergens.h"
#include "user.h"

namespace Picker {

const std::vector<std::string> BREAKFAST_KEYWORDS = {
    "pancake", "omelette", "porridge", "waffle", "toast", "oatmeal",
    "crepe", "granola", "cottage"};
const std::vector<std::string> LUNCH_KEYWORDS = {
    "soup", "fish", "chicken", "beef", "pasta", "salad", "rice", "curry"};
const std::vector<std::string> DINNER_KEYWORDS = {
    "chicken", "beef", "fish", "pasta", "curry", "stew", "roast",
    "casserole"};
const std::vector<std::string> SNACK_KEYWORDS = {
    "sandwich", "salad", "toast", "smoothie", "fruit", "muffin", "snack",
    "cake"};

namespace {

Sources default_sources() {
  return {[](const std::string& query) { return MealDB::search_by_name(query); },
          [](Dish& dish) { FoodDataCentral::calculate_dish(dish); }};
}

Sources& sources() {
  static Sources current = default_sources();
  return current;
}

void remember(Http::NetStatus& target, Http::NetStatus status) {
  if (target == Http::NetStatus::Ok) {
    target = status;
  }
}

bool is_disliked(const Dish& dish, const User& user) {
  for (const std::string& disliked : user.disliked_dishes) {
    if (Auxiliary::contains_ci(dish.id, disliked) ||
        Auxiliary::contains_ci(dish.name, disliked)) {
      return true;
    }
  }
  return false;
}

bool is_used(const Dish& dish,
             const std::unordered_set<std::string>& used_ids) {
  return !dish.id.empty() && used_ids.count(dish.id) > 0;
}

constexpr double kLikedBonus = 0.1;

std::optional<Dish> choose_best(
    const std::vector<Dish>& dishes, const User& user,
    const std::string& category,
    const std::unordered_set<std::string>* liked_ids = nullptr) {
  if (dishes.empty()) {
    return std::nullopt;
  }

  std::vector<ScoredDish> scored =
      get_scored_candidates(dishes, user, category);
  if (liked_ids != nullptr) {
    for (ScoredDish& item : scored) {
      if (!item.dish.id.empty() && liked_ids->count(item.dish.id) > 0) {
        item.parameter += kLikedBonus;
      }
    }
  }
  scored = sort_candidates(std::move(scored));
  if (scored.empty()) {
    return std::nullopt;
  }

  const std::size_t pool_size = std::min<std::size_t>(3, scored.size());
  static std::mt19937 generator(std::random_device{}());
  std::uniform_int_distribution<std::size_t> distribution(0, pool_size - 1);
  return scored[distribution(generator)].dish;
}

}

void set_sources(Sources replacement) {
  sources() = std::move(replacement);
}

void reset_sources() {
  sources() = default_sources();
}

void fit_portions(std::vector<Dish>& menu, int calorie_norm) {
  for (Dish& dish : menu) {
    dish.portion = 1.0;
  }
  if (calorie_norm <= 0) {
    return;
  }

  std::vector<Dish*> scalable;
  double share_sum = 0.0;
  double fixed_calories = 0.0;
  for (Dish& dish : menu) {
    const double share = Reasoner::meal_fraction(dish.category);
    if (dish.total_nutrition.calories > 0.0 && share > 0.0) {
      scalable.push_back(&dish);
      share_sum += share;
    } else {
      fixed_calories += dish.total_nutrition.calories;
    }
  }
  if (scalable.empty()) {
    return;
  }

  const double budget = static_cast<double>(calorie_norm) - fixed_calories;
  if (budget <= 0.0) {
    return;
  }

  long long remaining = std::llround(budget);
  for (std::size_t index = 0; index < scalable.size(); ++index) {
    Dish& dish = *scalable[index];
    long long target = remaining;
    if (index + 1 < scalable.size()) {
      const double share = Reasoner::meal_fraction(dish.category) / share_sum;
      target = std::min(remaining, std::llround(budget * share));
    }
    if (target <= 0) {
      continue;
    }
    remaining -= target;
    dish.portion = static_cast<double>(target) / dish.total_nutrition.calories;
  }
}

std::vector<Dish> remove_allergens(const std::vector<Dish>& dishes,
                                   const User& user) {
  std::vector<Dish> result;
  for (const Dish& dish : dishes) {
    bool excluded = is_disliked(dish, user);
    for (const Ingredient& ingredient : dish.ingredients) {
      for (const std::string& allergen : user.allergens) {
        if (Allergens::matches(ingredient.name, allergen)) {
          excluded = true;
          break;
        }
      }
      if (excluded) {
        break;
      }
    }
    if (!excluded) {
      result.push_back(dish);
    }
  }
  return result;
}

std::vector<Dish> find_candidates(
    const User& user, const std::string& category, bool include_local,
    const std::unordered_set<std::string>& used_ids,
    Http::NetStatus* network) {
  Http::NetStatus status = Http::NetStatus::Ok;
  std::vector<Dish> result;
  std::unordered_set<std::string> seen;
  const std::vector<Dish> liked_recipes = RecipeStorage::load_liked_recipes();
  const std::unordered_set<std::string> seen_ids =
      RecipeStorage::load_seen_recipe_ids();
  std::unordered_set<std::string> liked_ids;
  for (const Dish& saved : liked_recipes) {
    if (!saved.id.empty()) {
      liked_ids.insert(saved.id);
    }
  }

  if (include_local) {
    for (const Dish& saved : liked_recipes) {
      if (saved.category == category && !is_used(saved, used_ids) &&
          !is_disliked(saved, user) &&
          (saved.id.empty() || seen.insert(saved.id).second)) {
        result.push_back(saved);
      }
    }
  }

  const std::unordered_map<std::string, std::vector<std::string>> search_terms = {
      {"breakfast", BREAKFAST_KEYWORDS}, {"lunch", LUNCH_KEYWORDS},
      {"dinner", DINNER_KEYWORDS}, {"snack", SNACK_KEYWORDS}};
  const auto terms = search_terms.find(category);

  if (terms != search_terms.end()) {
    for (const std::string& term : terms->second) {
      MealDB::SearchResult found = sources().search(term);
      remember(status, found.status);
      if (found.status == Http::NetStatus::NoConnection ||
          found.status == Http::NetStatus::RateLimited) {
        break;
      }
      for (Dish& dish : found.dishes) {
        dish.category = category;
        if (is_used(dish, used_ids) ||
            (!include_local && !dish.id.empty() && liked_ids.count(dish.id) > 0) ||
            (!dish.id.empty() && !seen.insert(dish.id).second) ||
            seen_ids.count(dish.id) > 0) {
          continue;
        }
        result.push_back(std::move(dish));
      }
    }
  }

  if (network != nullptr) {
    *network = status;
  }
  return remove_allergens(result, user);
}

std::vector<ScoredDish> get_scored_candidates(
    const std::vector<Dish>& dishes, const User& user,
    const std::string& category) {
  std::vector<ScoredDish> scored;
  scored.reserve(dishes.size());
  for (const Dish& source_dish : dishes) {
    Dish dish = source_dish;
    sources().calculate(dish);
    const double score = Reasoner::total_compliance(dish, user, category);
    scored.push_back({std::move(dish), score});
  }
  return scored;
}

std::vector<ScoredDish> sort_candidates(std::vector<ScoredDish> dishes) {
  std::stable_sort(dishes.begin(), dishes.end(),
                   [](const ScoredDish& first, const ScoredDish& second) {
                     return first.parameter > second.parameter;
                   });
  return dishes;
}

Selection find_suitable_dish(
    User& user, const std::string& category, bool include_local,
    const std::unordered_set<std::string>& used_ids) {
  Selection selection;
  const std::vector<Dish> candidates = find_candidates(
      user, category, include_local, used_ids, &selection.network);
  selection.dish = choose_best(candidates, user, category);
  return selection;
}

DailyMenu suggest_daily_menu(
    User& user, std::unordered_set<std::string>* used_ids) {
  std::unordered_set<std::string> local_used;
  if (used_ids == nullptr) {
    local_used = RecipeStorage::load_menu_used_ids();
    const std::vector<Dish> saved_recipes = RecipeStorage::load_liked_recipes();
    std::size_t used_local_count = 0;
    for (const Dish& dish : saved_recipes) {
      if (!dish.id.empty() && local_used.count(dish.id) > 0) {
        ++used_local_count;
      }
    }
    if (!saved_recipes.empty() && used_local_count >= saved_recipes.size()) {
      RecipeStorage::reset_menu_used_ids();
      local_used.clear();
    }
    used_ids = &local_used;
  }

  const std::vector<std::string> categories = {
      "breakfast", "lunch", "dinner", "snack"};
  const std::vector<Dish> liked_recipes = RecipeStorage::load_liked_recipes();
  std::unordered_set<std::string> local_ids;
  for (const Dish& dish : liked_recipes) {
    if (!dish.id.empty()) {
      local_ids.insert(dish.id);
    }
  }
  std::vector<std::optional<Dish>> menu;
  menu.reserve(categories.size());
  Http::NetStatus network = Http::NetStatus::Ok;

  bool has_new_dish = false;
  for (const std::string& category : categories) {
    Http::NetStatus status = Http::NetStatus::Ok;
    const std::vector<Dish> candidates =
        find_candidates(user, category, true, *used_ids, &status);
    remember(network, status);

    std::optional<Dish> selected =
        choose_best(candidates, user, category, &local_ids);

    if (selected.has_value()) {
      if (!selected->id.empty()) {
        used_ids->insert(selected->id);
      }
      const bool is_local = !selected->id.empty() &&
          local_ids.count(selected->id) > 0;
      if (!is_local) {
        has_new_dish = true;
      } else if (used_ids == &local_used) {
        RecipeStorage::mark_menu_recipe_used(selected->id);
      }
    }
    menu.push_back(std::move(selected));
  }

  if (!has_new_dish && network == Http::NetStatus::Ok) {
    for (std::size_t index = 0; index < menu.size(); ++index) {
      if (menu[index].has_value()) {
        const std::string category = categories[index];
        Selection selection =
            find_suitable_dish(user, category, false, *used_ids);
        remember(network, selection.network);
        std::optional<Dish>& fresh = selection.dish;
        if (fresh.has_value()) {
          if (!menu[index]->id.empty()) {
            used_ids->erase(menu[index]->id);
          }
          menu[index] = std::move(fresh);
          if (!menu[index]->id.empty()) {
            used_ids->insert(menu[index]->id);
          }
          break;
        }
      }
    }
  }

  return {std::move(menu), network};
}

}
