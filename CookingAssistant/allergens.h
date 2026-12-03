#pragma once

#include <string>

namespace Allergens {

// true, если ингредиент может содержать аллерген, заданный ключевым словом
// из meal_rules.json. Учитывает синонимы (flour -> wheat) и ложные
// совпадения (eggplant не содержит egg).
bool matches(const std::string& ingredient_name, const std::string& keyword);

}  // namespace Allergens
