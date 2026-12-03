#include <chrono>
#include <iostream>
#include <algorithm>
#include <cctype>
#include <vector>
#include "food_data_central.h"
#include <nlohmann/json.hpp>

#include <cstdlib>
#include <cstdio>
#include <string>
#include <optional>
#include <unordered_map>
#include <utility>
#include "nutrition_calculator.h"
#include "measure_converter.h"
#include "sqlmanager.h"
#include "http_client.h"

using json = nlohmann::json;

namespace {

    // После обрыва связи новые запросы к USDA на время не отправляются,
    // чтобы не ждать таймаут на каждом ингредиенте.
    std::chrono::steady_clock::time_point usda_blocked_until{};

    std::string url_encode(const std::string& value) {
        std::string result;
        char buffer[4];

        for (unsigned char c : value) {
            if ((c >= 'a' && c <= 'z') ||
                (c >= 'A' && c <= 'Z') ||
                (c >= '0' && c <= '9') ||
                c == '-' || c == '_' || c == '.' || c == '~') {
                result += static_cast<char>(c);
            }
            else {
                std::snprintf(buffer, sizeof(buffer), "%%%02X", c);
                result += buffer;
            }
        }

        return result;
    }

    // BEGIN HELPERS

    // Убирает пробелы, переводы строк и кавычки по краям ключа.
    // Невидимый символ в ключе (например, '\r' или пробел) попадает прямо в строку запроса,
    // и nginx отвечает на такой запрос "400 Bad Request".
    std::string clean_key(const std::string& raw) {
        auto is_junk = [](unsigned char c) {
            return std::isspace(c) || c == '"' || c == '\'';
            };

        std::size_t begin = 0;
        std::size_t end = raw.size();

        while (begin < end && is_junk(static_cast<unsigned char>(raw[begin]))) ++begin;
        while (end > begin && is_junk(static_cast<unsigned char>(raw[end - 1]))) --end;

        return raw.substr(begin, end - begin);
    }

    // Ключ api.data.gov состоит только из латинских букв и цифр.
    bool key_looks_valid(const std::string& key) {
        if (key.empty()) return false;

        for (unsigned char c : key) {
            if (!std::isalnum(c)) return false;
        }
        return true;
    }

    // Адрес запроса поиска в том виде, как он показан в документации USDA.
    // restrict_types = true добавляет фильтр по типам данных (обычные продукты):
    // запятая без кодирования, пробел как %20, без скобок.
    std::string build_search_path(
        const std::string& key,
        const std::string& query,
        bool restrict_types
    ) {
        std::string path =
            "/fdc/v1/foods/search?api_key=" + key +
            "&query=" + url_encode(query) +
            "&pageSize=" + (restrict_types ? "5" : "10");

        if (restrict_types)
            path += "&dataType=SR%20Legacy,Foundation";

        return path;
    }

    // END HELPERS

    Http::Response http_get(const std::string& path) {
        return Http::get("api.nal.usda.gov", path);
    }

    bool should_ignore_nutrition(
        const std::string& ingredient_name,
        const std::string& measure
    ) {
        // Приводим строку к нижнему регистру.
        auto normalize = [](std::string value) {
            std::transform(
                value.begin(),
                value.end(),
                value.begin(),
                [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                }
            );

            return value;
            };

        const std::string name = normalize(ingredient_name);
        const std::string amount = normalize(measure);

        // Не учитываем неопределённые количества.
        if (amount.find("to taste") != std::string::npos ||
            amount.find("pinch") != std::string::npos ||
            amount.find("garnish") != std::string::npos) {
            return true;
        }

        // Список соли и специй, калорийность которых игнорируем.
        const std::vector<std::string> ignored_ingredients = {
            "salt",
            "sea salt",
            "table salt",
            "kosher salt",

            "pepper",
            "black pepper",
            "white pepper",
            "red pepper flakes",

            "allspice",
            "cinnamon",
            "paprika",
            "nutmeg",
            "cumin",
            "coriander",
            "turmeric",
            "ginger powder",
            "garlic powder",
            "onion powder",
            "cayenne",
            "cayenne pepper",
            "chili powder",
            "chilli powder",
            "chili flakes",
            "chilli flakes",
            "cloves",
            "seasoning",
            "old bay"
        };

        return std::find(
            ignored_ingredients.begin(),
            ignored_ingredients.end(),
            name
        ) != ignored_ingredients.end();
    }

    bool is_generic_food(const json& food) {
        auto it = food.find("dataType");

        if (it == food.end() || !it->is_string())
            return true;

        const std::string type = it->get<std::string>();

        return type == "Foundation" ||
            type == "SR Legacy" ||
            type == "Survey (FNDDS)";
    }

    std::optional<Nutrition> parse_nutrition(const json& food) {
        if (!food.contains("foodNutrients") ||
            !food["foodNutrients"].is_array()) {
            return std::nullopt;
        }

        Nutrition result{};

        bool has_calories = false;
        bool has_proteins = false;
        bool has_fats = false;
        bool has_carbs = false;

        for (const auto& nutrient : food["foodNutrients"]) {
            const std::string name =
                nutrient.value("nutrientName", "");

            std::string unit =
                nutrient.value("unitName", "");

            // Приводим единицы измерения к нижнему регистру.
            std::transform(
                unit.begin(),
                unit.end(),
                unit.begin(),
                [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                }
            );

            if (!nutrient.contains("value")) continue;
            double value = 0.0;
            const auto& raw_value = nutrient["value"];
            if (raw_value.is_number()) {
                value = raw_value.get<double>();
            } else if (raw_value.is_string()) {
                std::string raw = raw_value.get<std::string>();
                const auto first = raw.find_first_not_of(" \t\r\n");
                if (first == std::string::npos) continue;
                const auto last = raw.find_last_not_of(" \t\r\n");
                raw = raw.substr(first, last - first + 1);
                std::replace(raw.begin(), raw.end(), ',', '.');
                try {
                    std::size_t parsed = 0;
                    value = std::stod(raw, &parsed);
                    if (parsed != raw.size()) continue;
                } catch (const std::exception&) {
                    continue;
                }
            } else {
                continue;
            }

            if (name == "Energy" &&
                (unit == "kcal" || unit == "kj")) {

                if (!has_calories || unit == "kcal") {
                    result.calories =
                        unit == "kj" ? value / 4.184 : value;
                    has_calories = true;
                }
            }
            else if (name == "Protein" && unit == "g") {
                result.proteins = value;
                has_proteins = true;
            }
            else if (name == "Total lipid (fat)" && unit == "g") {
                result.fats = value;
                has_fats = true;
            }
            else if (name == "Carbohydrate, by difference" &&
                unit == "g") {
                result.carbohydrates = value;
                has_carbs = true;
            }
        }

        if (!has_calories || !has_proteins ||
            !has_fats || !has_carbs) {
            return std::nullopt;
        }

        return result;
    }


}

namespace FoodDataCentral {


    std::optional<Nutrition> get_nutrition_uncached(
        const std::string& ingredient_name,
        bool& temporary_failure
    ) {
        // 1. Ключ из переменной окружения. Его нигде не печатаем.
        char* raw_key = nullptr;
        size_t raw_key_size = 0;

        if (_dupenv_s(&raw_key, &raw_key_size, "FDC_API_KEY") != 0 ||
            raw_key == nullptr) {
            std::cout << "[USDA] FDC_API_KEY is not set\n";
            return std::nullopt;
        }

        const std::string key = clean_key(raw_key);
        free(raw_key);

        if (!key_looks_valid(key)) {
            // Показываем только длину, а не сам ключ.
            std::cout << "[USDA] FDC_API_KEY looks wrong (length "
                << key.size()
                << "): it must contain only letters and digits\n";
            return std::nullopt;
        }

        std::cout << "[USDA] Searching: " << ingredient_name << '\n';

        // 2. Сначала запрос с фильтром по типам данных.
        // Если сервер отклонил его (400), повторяем запрос без фильтра:
        // так сразу видно, виноват ли фильтр.
        Http::Response response = http_get(
            build_search_path(key, ingredient_name, true)
        );

        if (response.status == 400) {
            std::cout << "[USDA] HTTP 400 with dataType filter, "
                "retrying without it\n";

            response = http_get(
                build_search_path(key, ingredient_name, false)
            );
        }

        if (response.status != 200) {
            // Временные ошибки не кэшируются.
            temporary_failure = response.status == 0 ||
                response.status == 429 || response.status >= 500;
            if (response.status == 0) {
                usda_blocked_until = std::chrono::steady_clock::now() +
                    std::chrono::seconds(60);
                std::cout << "[USDA] No response (network problem?)\n";
            }
            else if (response.status == 403) {
                std::cout << "[USDA] HTTP 403: the API key was rejected\n";
            }
            else if (response.status == 429) {
                std::cout << "[USDA] HTTP 429: rate limit exceeded, "
                    "try again later\n";
            }
            else {
                std::cout << "[USDA] HTTP error: " << response.status << '\n';
            }

            return std::nullopt;
        }


        try {
            const json root = json::parse(response.body);

            if (!root.contains("foods") ||
                !root["foods"].is_array() ||
                root["foods"].empty()) {

                std::cout << "[USDA] No products found: "
                    << ingredient_name << '\n';

                return std::nullopt;
            }

            for (const auto& food : root["foods"]) {
                if (!is_generic_food(food))
                    continue;

                auto nutrition = parse_nutrition(food);

                if (nutrition.has_value()) {
                    std::cout << "[USDA] Nutrition data successfully parsed!\n";
                    return nutrition;
                }
            }

            std::cout << "[USDA] No product contains all required nutrients for: "
                << ingredient_name << '\n';

            return std::nullopt;
        }
        catch (const json::exception& e) {
            std::cout << "[USDA] JSON error: "
                << e.what() << '\n';
            return std::nullopt;
        }
    }

    std::optional<Nutrition> get_nutrition(
        const std::string& ingredient_name) {
        static std::unordered_map<std::string, std::optional<Nutrition>> cache;
        std::string key = ingredient_name;
        std::transform(key.begin(), key.end(), key.begin(),
                       [](unsigned char character) {
                         return static_cast<char>(std::tolower(character));
                       });
        const auto cached = cache.find(key);
        if (cached != cache.end()) {
            return cached->second;
        }
        if (std::chrono::steady_clock::now() < usda_blocked_until) {
            return std::nullopt;
        }
        bool temporary_failure = false;
        const std::optional<Nutrition> result =
            get_nutrition_uncached(ingredient_name, temporary_failure);
        if (!temporary_failure) {
            cache.emplace(std::move(key), result);
        }
        return result;
    }

    void calculate_dish(Dish& dish) {
        for (Ingredient& ingredient : dish.ingredients) {
            if (!ingredient.weight_grams.has_value()) {
                const auto weight = MeasureConverter::get_weight(
                    ingredient.name, ingredient.measure);
                if (weight.has_value()) {
                    ingredient.weight_grams = weight->grams;
                    ingredient.weight_is_estimated = weight->estimated;
                }
            }
        }

        SQLManager::fill_nutrients(dish.ingredients);
        char* api_key_buffer = nullptr;
        size_t buffer_size = 0;

        errno_t error = _dupenv_s(&api_key_buffer, &buffer_size, "FDC_API_KEY");

        std::string api_key;

        if (error == 0 && api_key_buffer != nullptr) {
          api_key = api_key_buffer;
          std::free(api_key_buffer);
        }
        for (Ingredient& ingredient : dish.ingredients) {
            const bool has_nutrition =
                ingredient.nutrition_per_100g.calories != 0.0 ||
                ingredient.nutrition_per_100g.proteins != 0.0 ||
                ingredient.nutrition_per_100g.fats != 0.0 ||
                ingredient.nutrition_per_100g.carbohydrates != 0.0;
          if (!has_nutrition && !api_key.empty()) {
                const auto nutrition = get_nutrition(ingredient.name);
                if (nutrition.has_value()) {
                    ingredient.nutrition_per_100g = *nutrition;
                }
            }
            if (ingredient.weight_grams.has_value() &&
                (ingredient.nutrition_per_100g.calories != 0.0 ||
                 ingredient.nutrition_per_100g.proteins != 0.0 ||
                 ingredient.nutrition_per_100g.fats != 0.0 ||
                 ingredient.nutrition_per_100g.carbohydrates != 0.0)) {
                ingredient.nutrition_for_amount =
                    NutritionCalculator::calculate_ingredient(
                        *ingredient.weight_grams,
                        ingredient.nutrition_per_100g);
                ingredient.nutrition_calculated = true;
            }
        }
        NutritionCalculator::calculate_dish(dish);
    }
}