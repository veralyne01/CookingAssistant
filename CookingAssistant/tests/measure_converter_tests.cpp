#include "test_support.h"
#include "measure_converter.h"

using MeasureConverter::MeasureUnit;

TEST(MeasureConverterTests, ParsesIntegerGrams) {
    const auto result = MeasureConverter::parse_measure("250 g");
    ASSERT_TRUE(result);
    EXPECT_DOUBLE_EQ(result->amount, 250);
    EXPECT_EQ(result->unit, MeasureUnit::GRAM);
}

TEST(MeasureConverterTests, ParsesDecimalComma) {
    const auto result = MeasureConverter::parse_measure("1,5 kg");
    ASSERT_TRUE(result);
    EXPECT_DOUBLE_EQ(result->amount, 1.5);
    EXPECT_EQ(result->unit, MeasureUnit::KILOGRAM);
}

TEST(MeasureConverterTests, ParsesDecimalPointAndCaseInsensitively) {
    const auto result = MeasureConverter::parse_measure("2 TABLESPOONS");
    ASSERT_TRUE(result);
    EXPECT_DOUBLE_EQ(result->amount, 2);
    EXPECT_EQ(result->unit, MeasureUnit::TABLESPOON);
}

TEST(MeasureConverterTests, ParsesAmountWithoutUnitAsPieces) {
    const auto result = MeasureConverter::parse_measure("3");
    ASSERT_TRUE(result);
    EXPECT_DOUBLE_EQ(result->amount, 3);
    EXPECT_EQ(result->unit, MeasureUnit::PIECE);
}

TEST(MeasureConverterTests, ParsesPinchWithoutAmount) {
    const auto result = MeasureConverter::parse_measure("pinch");
    ASSERT_TRUE(result);
    EXPECT_DOUBLE_EQ(result->amount, 1);
    EXPECT_EQ(result->unit, MeasureUnit::PINCH);
}

TEST(MeasureConverterTests, TrimsWhitespace) {
    const auto result = MeasureConverter::parse_measure("  100   grams  ");
    ASSERT_TRUE(result);
    EXPECT_DOUBLE_EQ(result->amount, 100);
    EXPECT_EQ(result->unit, MeasureUnit::GRAM);
}

TEST(MeasureConverterTests, RejectsEmptyMeasure) {
    EXPECT_FALSE(MeasureConverter::parse_measure(""));
}

TEST(MeasureConverterTests, RejectsZeroAmount) {
    EXPECT_FALSE(MeasureConverter::parse_measure("0 g"));
}

TEST(MeasureConverterTests, RejectsNegativeAmount) {
    EXPECT_FALSE(MeasureConverter::parse_measure("-2 g"));
}

TEST(MeasureConverterTests, RejectsUnknownUnit) {
    EXPECT_FALSE(MeasureConverter::parse_measure("2 handfuls"));
}

TEST(MeasureConverterTests, RejectsMalformedAmount) {
    EXPECT_FALSE(MeasureConverter::parse_measure("two cups"));
    EXPECT_FALSE(MeasureConverter::parse_measure("1.2.3 g"));
}

TEST(MeasureConverterTests, ConvertsKilogramsToGrams) {
    const auto result = MeasureConverter::get_weight("flour", "0.5 kg");
    ASSERT_TRUE(result);
    EXPECT_NEAR(result->grams, 500, 1e-9);
    EXPECT_FALSE(result->estimated);
}

TEST(MeasureConverterTests, ConvertsOuncesToGrams) {
    const auto result = MeasureConverter::get_weight("flour", "2 oz");
    ASSERT_TRUE(result);
    EXPECT_NEAR(result->grams, 56.699, 1e-6);
    EXPECT_FALSE(result->estimated);
}

TEST(MeasureConverterTests, ConvertsMillilitersUsingIngredientDensity) {
    const auto result = MeasureConverter::get_weight("milk", "100 ml");
    ASSERT_TRUE(result);
    EXPECT_NEAR(result->grams, 103, 1e-9);
    EXPECT_TRUE(result->estimated);
}

TEST(MeasureConverterTests, RejectsVolumeWhenDensityIsUnknown) {
    EXPECT_FALSE(MeasureConverter::get_weight("unknown ingredient", "100 ml"));
}

TEST(MeasureConverterTests, ConvertsTablespoonsOfOliveOil) {
    const auto result = MeasureConverter::get_weight("olive oil", "2 tbsp");
    ASSERT_TRUE(result);
    EXPECT_NEAR(result->grams, 27.3, 1e-9);
    EXPECT_TRUE(result->estimated);
}

TEST(MeasureConverterTests, ConvertsPiecesOfEgg) {
    const auto result = MeasureConverter::get_weight("egg", "2 pieces");
    ASSERT_TRUE(result);
    EXPECT_NEAR(result->grams, 100, 1e-9);
    EXPECT_TRUE(result->estimated);
}

TEST(MeasureConverterTests, ConvertsGarlicCloves) {
    const auto result = MeasureConverter::get_weight("garlic", "3 cloves");
    ASSERT_TRUE(result);
    EXPECT_NEAR(result->grams, 9, 1e-9);
}

TEST(MeasureConverterTests, ConvertsPinchOfSalt) {
    const auto result = MeasureConverter::get_weight("salt", "2 pinches");
    ASSERT_TRUE(result);
    EXPECT_NEAR(result->grams, 0.72, 1e-9);
    EXPECT_TRUE(result->estimated);
}

TEST(MeasureConverterTests, RejectsUnsupportedPinchIngredient) {
    EXPECT_FALSE(MeasureConverter::get_weight("tomato", "pinch"));
}

TEST(MeasureConverterTests, RejectsUnsupportedPieceIngredient) {
    EXPECT_FALSE(MeasureConverter::get_weight("unknown ingredient", "2 pieces"));
}

TEST(MeasureConverterTests, RejectsNonPositiveParsedMeasureDuringConversion) {
    const MeasureConverter::ParsedMeasure measure{0, MeasureUnit::GRAM};
    EXPECT_FALSE(MeasureConverter::convert_to_grams("flour", measure));
}
