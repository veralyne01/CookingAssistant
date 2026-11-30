#pragma once
#include "dishes.h"
#include <optional>
#include <string>
#include <vector>
#include "user.h"
#include "http_client.h"

// Клиент TheMealDB. Функции не бросают исключений. search_by_name сообщает
// причину неудачи в status, остальные возвращают пустой результат.
namespace MealDB {
    struct SearchResult {
        Http::NetStatus status = Http::NetStatus::Ok;
        std::vector<Dish> dishes;
    };

    // Разбирает тело ответа search.php.
    SearchResult parse_search_response(const Http::Response& response);

    // filter.php?c=...  -> только id блюд категории (без ингредиентов)
    std::vector<std::string> filter_ids_by_category(const std::string& category);

    // search.php?s=...  -> полные данные блюд, в названии которых есть query
    SearchResult search_by_name(const std::string& query);

    // lookup.php?i=...  -> полные данные одного блюда
    std::optional<Dish> lookup_by_id(const std::string& id);

}
