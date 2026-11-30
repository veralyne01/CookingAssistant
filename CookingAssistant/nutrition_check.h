#pragma once

#include <string>
#include <vector>

#include "dishes.h"

namespace NutritionCheck {

// Проверяет правдоподобность калорийности блюда. Возвращает список замечаний;
// пустой список: явных проблем не найдено.
std::vector<std::string> find_problems(const Dish& dish);

}  // namespace NutritionCheck
