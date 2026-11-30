
#include "measure_converter.h"

#include <regex>
#include <algorithm>
#include <cctype>
#include <unordered_map>
#include <string>
#include <optional>

namespace MeasureConverter {

    namespace {
        std::string normalize(std::string value) {
            std::transform(
                value.begin(),
                value.end(),
                value.begin(),
                [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                }
            );

            return value;
        }
        std::string trim(const std::string& value) {
            const size_t first = value.find_first_not_of(" \t\r\n");

            if (first == std::string::npos)
                return "";

            const size_t last = value.find_last_not_of(" \t\r\n");

            return value.substr(first, last - first + 1);
        }

        bool contains(
            const std::string& name,
            const std::string& word
        ) {
            return name.find(word) != std::string::npos;
        }

        MeasureUnit identify_unit(const std::string& raw_unit) {
            const std::string unit = normalize(raw_unit);

            static const std::unordered_map<std::string, MeasureUnit> units = {

                {"g", MeasureUnit::GRAM},
                {"gram", MeasureUnit::GRAM},
                {"grams", MeasureUnit::GRAM},

                {"kg", MeasureUnit::KILOGRAM},
                {"kilogram", MeasureUnit::KILOGRAM},
                {"kilograms", MeasureUnit::KILOGRAM},

                {"oz", MeasureUnit::OUNCE},
                {"ounce", MeasureUnit::OUNCE},
                {"ounces", MeasureUnit::OUNCE},

                {"lb", MeasureUnit::POUND},
                {"lbs", MeasureUnit::POUND},
                {"pound", MeasureUnit::POUND},
                {"pounds", MeasureUnit::POUND},

                {"ml", MeasureUnit::MILLILITER},
                {"milliliter", MeasureUnit::MILLILITER},
                {"milliliters", MeasureUnit::MILLILITER},
                {"millilitre", MeasureUnit::MILLILITER},
                {"millilitres", MeasureUnit::MILLILITER},

                {"l", MeasureUnit::LITER},
                {"liter", MeasureUnit::LITER},
                {"liters", MeasureUnit::LITER},
                {"litre", MeasureUnit::LITER},
                {"litres", MeasureUnit::LITER},

                {"tsp", MeasureUnit::TEASPOON},
                {"teaspoon", MeasureUnit::TEASPOON},
                {"teaspoons", MeasureUnit::TEASPOON},

                {"tbs", MeasureUnit::TABLESPOON},
                {"tbsp", MeasureUnit::TABLESPOON},
                {"tablespoon", MeasureUnit::TABLESPOON},
                {"tablespoons", MeasureUnit::TABLESPOON},

                {"cup", MeasureUnit::CUP},
                {"cups", MeasureUnit::CUP},

                {"fl oz", MeasureUnit::FLUID_OUNCE},
                {"fluid ounce", MeasureUnit::FLUID_OUNCE},
                {"fluid ounces", MeasureUnit::FLUID_OUNCE},

                {"piece", MeasureUnit::PIECE},
                {"pieces", MeasureUnit::PIECE},
                {"pc", MeasureUnit::PIECE},
                {"pcs", MeasureUnit::PIECE},

                {"slice", MeasureUnit::SLICE},
                {"slices", MeasureUnit::SLICE},

                {"strip", MeasureUnit::STRIP},
                {"strips", MeasureUnit::STRIP},

                {"clove", MeasureUnit::CLOVE},
                {"cloves", MeasureUnit::CLOVE},

                {"small", MeasureUnit::SMALL},
                {"medium", MeasureUnit::MEDIUM},
                {"large", MeasureUnit::LARGE},

                {"pinch", MeasureUnit::PINCH},
                {"pinches", MeasureUnit::PINCH}
            };

            auto it = units.find(unit);

            if (it == units.end())
                return MeasureUnit::UNKNOWN;

            return it->second;
        }

        std::optional<double> get_density(
            const std::string& raw_name
        ) {
            const std::string name = normalize(raw_name);

            if (contains(name, "olive oil") ||
                contains(name, "vegetable oil") ||
                contains(name, "sunflower oil") ||
                contains(name, "canola oil")) {
                return 0.91;
            }

            if (contains(name, "milk") ||
                contains(name, "cream")) {
                return 1.03;
            }

            if (contains(name, "maple syrup"))
                return 1.33;

            if (contains(name, "honey"))
                return 1.42;

            if (contains(name, "salt"))
                return 1.20;

            if (contains(name, "flour"))
                return 0.53;

            if (contains(name, "sugar"))
                return 0.85;

            if (contains(name, "butter"))
                return 0.96;

            if (contains(name, "water"))
                return 1.0;

            if (contains(name, "soy sauce"))
                return 1.05;

            if (contains(name, "vinegar"))
                return 1.01;

            if (contains(name, "lemon juice"))
                return 1.03;

            return std::nullopt;
        }

        // Примерные массы штучных продуктов в граммах (съедобная часть).
        // 0: для этого размера значения нет.
        struct PieceWeight {
            const char* name;
            double small_size;
            double medium_size;  // также "piece" и число без единицы
            double large_size;
        };

        // Порядок важен: более длинные названия стоят раньше коротких
        // (eggplant до egg, sweet potato до potato).
        const PieceWeight kPieceWeights[] = {
            {"eggplant", 350, 450, 550},
            {"egg white", 27, 33, 38},
            {"egg yolk", 14, 17, 20},
            {"egg", 40, 50, 60},
            {"sweet potato", 100, 130, 200},
            {"potato", 100, 150, 250},
            {"cherry tomato", 12, 17, 22},
            {"tomato puree", 0, 0, 0},
            {"tomato", 90, 120, 180},
            {"spring onion", 10, 15, 25},
            {"red onion", 70, 110, 150},
            {"onion", 70, 110, 150},
            {"shallot", 20, 30, 45},
            {"carrot", 50, 60, 75},
            {"red pepper flakes", 0, 0, 0},
            {"bell pepper", 90, 120, 160},
            {"red pepper", 90, 120, 160},
            {"green pepper", 90, 120, 160},
            {"yellow pepper", 90, 120, 160},
            {"chilli", 5, 15, 25},
            {"chili", 5, 15, 25},
            {"cucumber", 200, 300, 400},
            {"courgette", 120, 200, 320},
            {"zucchini", 120, 200, 320},
            {"aubergine", 350, 450, 550},
            {"avocado", 120, 150, 200},
            {"mushroom", 10, 18, 25},
            {"leek", 60, 90, 150},
            {"celery", 20, 40, 60},
            {"pineapple", 0, 900, 0},
            {"apple", 150, 180, 220},
            {"banana", 100, 118, 135},
            {"lemon", 60, 85, 110},
            {"lime", 45, 65, 85},
            {"orange", 100, 130, 180},
            {"pear", 140, 175, 230},
            {"peach", 130, 150, 175},
            {"plum", 50, 65, 80},
            {"kiwi", 60, 75, 90},
            {"chicken breast", 130, 175, 230},
            {"chicken thigh", 80, 110, 140},
            {"chicken leg", 180, 230, 300},
            {"sausage", 45, 65, 90},
            {"tortilla", 30, 45, 70},
            {"bay lea", 0.2, 0.2, 0.2},
            {"parsley", 0, 2, 0},
        };

        std::optional<double> get_unit_weight(
            const std::string& raw_name,
            MeasureUnit unit
        ) {
            const std::string name = normalize(raw_name);

            if (contains(name, "garlic") &&
                (unit == MeasureUnit::CLOVE || unit == MeasureUnit::PIECE)) {
                return contains(name, "powder")
                    ? std::nullopt : std::optional<double>(3.0);
            }

            if (contains(name, "bacon") &&
                unit == MeasureUnit::STRIP) {
                return 8.0;
            }

            if (contains(name, "bread") &&
                unit == MeasureUnit::SLICE) {
                return 30.0;
            }

            for (const PieceWeight& entry : kPieceWeights) {
                if (!contains(name, entry.name)) continue;

                double weight = 0.0;
                if (unit == MeasureUnit::SMALL) weight = entry.small_size;
                else if (unit == MeasureUnit::LARGE) weight = entry.large_size;
                else if (unit == MeasureUnit::MEDIUM ||
                    unit == MeasureUnit::PIECE) weight = entry.medium_size;

                if (weight <= 0.0) return std::nullopt;
                return weight;
            }

            return std::nullopt;
        }

        // Приблизительная масса одной щепотки.
        std::optional<double> get_pinch_weight(
            const std::string& raw_name
        ) {
            const std::string name = normalize(raw_name);

            if (contains(name, "salt"))
                return 0.36;

            if (contains(name, "pepper"))
                return 0.15;

            if (contains(name, "allspice") ||
                contains(name, "cinnamon") ||
                contains(name, "paprika")) {
                return 0.20;
            }

            return std::nullopt;
        }
    }

    std::optional<ParsedMeasure> parse_measure(
        const std::string& raw_measure
    ) {
        const std::string measure = normalize(trim(raw_measure));

        if (measure.empty())
            return std::nullopt;
        if (measure == "pinch" || measure == "pinches") {
            return ParsedMeasure{
                1.0,
                MeasureUnit::PINCH
            };
        }
        static const std::regex pattern(
            R"(^\s*(\d+(?:[.,]\d+)?)\s*([a-z ]*)\s*$)"
        );

        std::smatch match;

        if (!std::regex_match(measure, match, pattern))
            return std::nullopt;

        std::string number = match[1].str();
        std::string unit_string = trim(match[2].str());

        std::replace(
            number.begin(),
            number.end(),
            ',',
            '.'
        );

        double amount;

        try {
            amount = std::stod(number);
        }
        catch (...) {
            return std::nullopt;
        }

        if (amount <= 0)
            return std::nullopt;

        MeasureUnit unit = unit_string.empty()
            ? MeasureUnit::PIECE
            : identify_unit(unit_string);

        if (unit == MeasureUnit::UNKNOWN)
            return std::nullopt;

        return ParsedMeasure{
            amount,
            unit
        };
    }

    std::optional<WeightResult> convert_to_grams(
        const std::string& ingredient_name,
        const ParsedMeasure& measure
    ) {
        const double amount = measure.amount;

        if (amount <= 0)
            return std::nullopt;

        switch (measure.unit) {

        case MeasureUnit::GRAM:
            return WeightResult{ amount, false };

        case MeasureUnit::KILOGRAM:
            return WeightResult{ amount * 1000.0, false };

        case MeasureUnit::OUNCE:
            return WeightResult{ amount * 28.3495, false };

        case MeasureUnit::POUND:
            return WeightResult{ amount * 453.592, false };

        default:
            break;
        }

        double volume_ml = 0.0;

        switch (measure.unit) {

        case MeasureUnit::MILLILITER:
            volume_ml = amount;
            break;

        case MeasureUnit::LITER:
            volume_ml = amount * 1000.0;
            break;

        case MeasureUnit::TEASPOON:
            volume_ml = amount * 5.0;
            break;

        case MeasureUnit::TABLESPOON:
            volume_ml = amount * 15.0;
            break;

        case MeasureUnit::CUP:
            volume_ml = amount * 240.0;
            break;

        case MeasureUnit::FLUID_OUNCE:
            volume_ml = amount * 29.5735;
            break;

        default:
            break;
        }

        if (volume_ml > 0) {
            auto density = get_density(ingredient_name);

            if (!density.has_value())
                return std::nullopt;

            return WeightResult{
                volume_ml * density.value(),
                true
            };
        }

        if (measure.unit == MeasureUnit::PINCH) {
            auto weight = get_pinch_weight(ingredient_name);

            if (!weight.has_value())
                return std::nullopt;

            return WeightResult{
                amount * weight.value(),
                true
            };
        }

        auto unit_weight = get_unit_weight(
            ingredient_name,
            measure.unit
        );

        if (!unit_weight.has_value())
            return std::nullopt;

        return WeightResult{
            amount * unit_weight.value(),
            true
        };
    }

    std::optional<WeightResult> get_weight(
        const std::string& ingredient_name,
        const std::string& measure
    ) {
        auto parsed = parse_measure(measure);

        if (!parsed.has_value())
            return std::nullopt;

        return convert_to_grams(
            ingredient_name,
            parsed.value()
        );
    }
}
