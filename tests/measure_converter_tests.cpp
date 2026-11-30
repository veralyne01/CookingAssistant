#include "measure_converter.h"
#include "test_framework.h"

using MeasureConverter::get_weight;
using MeasureConverter::MeasureUnit;
using MeasureConverter::parse_measure;

namespace {

double grams(const char* name, const char* measure) {
  const auto weight = get_weight(name, measure);
  return weight.has_value() ? weight->grams : -1.0;
}

}  // namespace

TEST(parse_numbers_and_units) {
  const auto measure = parse_measure("  1,5 Cups ");
  CHECK(measure.has_value());
  CHECK_NEAR(measure->amount, 1.5, 1e-9);
  CHECK(measure->unit == MeasureUnit::CUP);
  CHECK(parse_measure("3  tablespoons")->unit == MeasureUnit::TABLESPOON);
  CHECK(parse_measure("2")->unit == MeasureUnit::PIECE);
  CHECK(parse_measure("Pinch")->unit == MeasureUnit::PINCH);
}

TEST(parse_rejects_unsupported_input) {
  CHECK(!parse_measure("").has_value());
  CHECK(!parse_measure("to taste").has_value());
  CHECK(!parse_measure("0 g").has_value());
  CHECK(!parse_measure("2 buckets").has_value());
  // Известные ограничения разбора.
  CHECK(!parse_measure("1/2 cup").has_value());
  CHECK(!parse_measure("50ml/2fl oz").has_value());
}

TEST(mass_units) {
  CHECK_NEAR(grams("beef", "250g"), 250, 1e-9);
  CHECK_NEAR(grams("beef", "1 kg"), 1000, 1e-9);
  CHECK_NEAR(grams("beef", "2 oz"), 56.699, 1e-3);
  CHECK_NEAR(grams("beef", "1 lb"), 453.592, 1e-3);
  CHECK(!get_weight("beef", "250g")->estimated);
}

TEST(volume_units_use_density) {
  CHECK_NEAR(grams("Milk", "200ml"), 206, 1e-6);
  CHECK_NEAR(grams("Flour", "100ml"), 53, 1e-6);
  CHECK_NEAR(grams("Sugar", "3 tablespoons"), 38.25, 1e-6);
  CHECK(get_weight("Milk", "1 cup")->estimated);
  CHECK(grams("Dark Beer", "200ml") < 0);  // плотность неизвестна
}

TEST(piece_weights) {
  CHECK_NEAR(grams("Egg", "1"), 50, 1e-9);
  CHECK_NEAR(grams("Eggs", "2 large"), 120, 1e-9);
  CHECK_NEAR(grams("Egg Yolks", "2"), 34, 1e-9);
  CHECK_NEAR(grams("Eggplant", "1"), 450, 1e-9);
  CHECK_NEAR(grams("Onion", "1 large"), 150, 1e-9);
  CHECK_NEAR(grams("Sweet Potato", "1"), 130, 1e-9);
  CHECK_NEAR(grams("Potatoes", "2 medium"), 300, 1e-9);
  CHECK_NEAR(grams("Cherry Tomatoes", "10"), 170, 1e-9);
  CHECK_NEAR(grams("Garlic Clove", "3 cloves"), 9, 1e-9);
  CHECK_NEAR(grams("Bacon", "2 strips"), 16, 1e-9);
  CHECK_NEAR(grams("Bread", "2 slices"), 60, 1e-9);
}

TEST(unknown_pieces_have_no_weight) {
  CHECK(grams("Saffron", "2") < 0);
  CHECK(grams("Tomato Puree", "1") < 0);
  CHECK(grams("Red Pepper Flakes", "1") < 0);
}
