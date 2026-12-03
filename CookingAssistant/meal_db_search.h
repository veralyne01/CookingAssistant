#pragma once
#include "dishes.h"
#include <optional>
#include <string>
#include <vector>
#include "user.h"
#include "http_client.h"

namespace MealDB {
    struct SearchResult {
        Http::NetStatus status = Http::NetStatus::Ok;
        std::vector<Dish> dishes;
    };

    SearchResult parse_search_response(const Http::Response& response);

    std::vector<std::string> filter_ids_by_category(const std::string& category);

    SearchResult search_by_name(const std::string& query);

    std::optional<Dish> lookup_by_id(const std::string& id);

}
