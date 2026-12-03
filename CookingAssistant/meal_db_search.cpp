//Поиск по MealDB.com; конечный результат - массив из 20 блюд
#include "meal_db_search.h"
#include <nlohmann/json.hpp>
#include <cctype>
#include <cstdio>
#include "user.h"
#include <unordered_set>
#include "picker.h"
#include "food_data_central.h"

using json = nlohmann::json;

namespace {
    std::string url_encode(const std::string& s) {
        std::string out;
        char buf[4];
        for (unsigned char c : s) {
            if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
                out += static_cast<char>(c);
            }
            else {
                std::snprintf(buf, sizeof(buf), "%%%02X", c);
                out += buf;
            }
        }
        return out;
    }

    std::string http_get(const std::string& path) {
        const Http::Response response = Http::get("www.themealdb.com", path);
        return response.status == 200 ? response.body : std::string{};
    }

    std::string text(const json& j, const std::string& key) {
        auto it = j.find(key);
        if (it != j.end() && it->is_string()) return it->get<std::string>();
        return {};
    }

    std::string trim(const std::string& s) {
        const char* ws = " \t\r\n";
        const auto b = s.find_first_not_of(ws);
        if (b == std::string::npos) return {};
        const auto e = s.find_last_not_of(ws);
        return s.substr(b, e - b + 1);
    }

    Dish dish_from_json(const json& m) {
        Dish d;
        d.id = text(m, "idMeal");
        d.name = text(m, "strMeal");
        const std::string raw_category = text(m, "strCategory");
        d.category = raw_category;
        if (raw_category == "Breakfast") d.category = "breakfast";
        else if (raw_category == "Lunch") d.category = "lunch";
        else if (raw_category == "Dinner") d.category = "dinner";
        else if (raw_category == "Dessert" || raw_category == "Side" || raw_category == "Starter") d.category = "snack";
        d.area = text(m, "strArea");
        d.cuisine = d.area;
        if (d.area.empty()) d.area = text(m, "strCountry");
        d.instructions = text(m, "strInstructions");

        for (int i = 1; i <= 20; ++i) {
            const std::string ing =
                trim(text(m, "strIngredient" + std::to_string(i)));

            if (ing.empty()) continue;

            Ingredient ingredient;
            ingredient.name = ing;
            ingredient.measure =
                trim(text(m, "strMeasure" + std::to_string(i)));

            d.ingredients.push_back(ingredient);
        }

        return d;
    }

    json meals_array(const std::string& body) {
        if (body.empty()) return json::array();
        try {
            const json root = json::parse(body);
            if (root.contains("meals") && root.at("meals").is_array()) return root.at("meals");
        }
        catch (const json::exception&) {
            // битый ответ считаем отсутствием данных
        }
        return json::array();
    }

}

namespace MealDB {

    std::vector<std::string> filter_ids_by_category(const std::string& category) {
        std::vector<std::string> ids;
        const json meals = meals_array(http_get("/api/json/v1/1/filter.php?c=" + url_encode(category)));
        for (const auto& m : meals) {
            const std::string id = text(m, "idMeal");
            if (!id.empty()) ids.push_back(id);
        }
        return ids;
    }

    SearchResult parse_search_response(const Http::Response& response) {
        SearchResult result;
        result.status = Http::classify(response.status);
        if (result.status != Http::NetStatus::Ok) return result;
        try {
            const json root = json::parse(response.body);
            if (!root.is_object() || !root.contains("meals")) {
                result.status = Http::NetStatus::BadResponse;
                return result;
            }
            // "meals": null означает, что ничего не найдено.
            if (root.at("meals").is_array()) {
                for (const auto& m : root.at("meals")) {
                    result.dishes.push_back(dish_from_json(m));
                }
            }
        }
        catch (const json::exception&) {
            result.status = Http::NetStatus::BadResponse;
            result.dishes.clear();
        }
        return result;
    }

    SearchResult search_by_name(const std::string& query) {
        return parse_search_response(Http::get(
            "www.themealdb.com",
            "/api/json/v1/1/search.php?s=" + url_encode(query)));
    }

    std::optional<Dish> lookup_by_id(const std::string& id) {
        const json meals = meals_array(http_get("/api/json/v1/1/lookup.php?i=" + url_encode(id)));
        if (meals.empty()) return std::nullopt;
        return dish_from_json(meals.front());
    }
}