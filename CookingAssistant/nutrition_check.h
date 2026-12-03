#pragma once

#include <string>
#include <vector>

#include "dishes.h"

namespace NutritionCheck {

std::vector<std::string> find_problems(const Dish& dish);

}
