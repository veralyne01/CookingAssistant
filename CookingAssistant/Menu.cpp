#include "ui.h"

#include <exception>
#include <iostream>
#include <string>

#include "app_limits.h"

#include "profile_manager.h"
#include "recipe_storage.h"

namespace UI {

int read_menu_option(int min_value, int max_value) {
  while (true) {
    std::string input;
    std::cout << "> ";
    if (!std::getline(std::cin, input)) {
      return max_value;
    }
    if (input.empty()) {
      continue;
    }

    try {
      std::size_t parsed = 0;
      const int value = std::stoi(input, &parsed);
      if (parsed == input.size() && value >= min_value && value <= max_value) {
        return value;
      }
    } catch (const std::exception&) {
    }
    std::cout << "Invalid input! Please, try again\n";
  }
}

void show_about() {
  std::cout << "\n--- About ---\n"
            << "Cooking Assistant picks recipes and builds daily and weekly "
               "menus based on your profile, allergies and preferences.\n\n"
            << "Data sources:\n"
            << " - recipes: TheMealDB (themealdb.com);\n"
            << " - nutrition: local SQLite database (estimated values, not "
               "laboratory verified) and USDA FoodData Central;\n"
            << " - preference weights: food habits survey (47 respondents).\n\n"
            << "Warning: " << Limits::kMedicalDisclaimer << "\n"
            << Limits::kIngredientWarning << "\n"
            << "Press Enter to return.\n";
  std::string ignored;
  std::getline(std::cin, ignored);
}

void menu(User& user) {
  ProfileManager::read_user_from_file(user);
  while (true) {
    std::cout << "-------------------------\n"
              << " COOKING ASSISTANT 1.0.0\n"
              << "-------------------------\n"
              << "1. Profile\n"
              << "2. Quick dish selection\n"
              << "3. New menu for a day\n"
              << "4. New menu for a week\n"
              << "5. Saved menus\n"
              << "6. Search recipes\n"
              << "7. Saved recipes\n"
              << "8. About\n"
              << "9. Exit\n";

    switch (read_menu_option(1, 9)) {
      case 1:
        profile_menu(user);
        profile_options(user);
        break;
      case 2:
        quick_selection_menu(user);
        break;
      case 3: {
        const std::vector<Dish> daily_menu = show_daily_menu(user);
        if (daily_menu.empty()) {
          break;
        }
        std::cout << "Save this menu to favorites? (1. Yes / 2. No)\n";
        if (read_menu_option(1, 2) == 1) {
          std::cout << (RecipeStorage::save_favorite_menu(daily_menu)
                            ? "Menu saved.\n"
                            : "The menu was not saved.\n");
        }
        break;
      }
      case 4:
        show_weekly_menu(user);
        break;
      case 5:
        show_saved_menus(user);
        break;
      case 6:
        std::cout << "Use quick dish selection to get a new recipe.\n";
        break;
      case 7:
        show_saved_recipes(user);
        break;
      case 8:
        show_about();
        break;
      case 9:
        ProfileManager::save_user_to_file(user);
        return;
    }
  }
}

}
