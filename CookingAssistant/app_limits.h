#pragma once

namespace Limits {

inline constexpr int kMinAge = 18;
inline constexpr int kMaxAge = 100;

inline constexpr int kMinCaloriesFemale = 1200;
inline constexpr int kMinCaloriesMale = 1500;
inline constexpr int kMaxCalories = 6000;

inline constexpr const char* kMedicalDisclaimer =
    "This is not a medical recommendation. Consult a doctor before changing "
    "your diet.";

inline constexpr const char* kIngredientWarning =
    "Check the ingredients yourself: ingredient data may be incomplete.";

}
