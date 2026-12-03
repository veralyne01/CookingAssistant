#include "test_support.h"
#include "Auxiliary.h"

#include <stdexcept>

TEST(AuxiliaryTests, ConvertsAsciiToLowercase) {
    EXPECT_EQ(Auxiliary::lower("Chicken BREAST"), "chicken breast");
}

TEST(AuxiliaryTests, ContainsSubstringWithoutCaseSensitivity) {
    EXPECT_TRUE(Auxiliary::contains_ci("Chicken Breast", "breast"));
}

TEST(AuxiliaryTests, DoesNotFindMissingSubstring) {
    EXPECT_FALSE(Auxiliary::contains_ci("Chicken Breast", "salmon"));
}

TEST(AuxiliaryTests, EmptySearchTermNeverMatches) {
    EXPECT_FALSE(Auxiliary::contains_ci("Chicken Breast", ""));
    EXPECT_FALSE(Auxiliary::contains_ci("Chicken Breast", "  \t "));
}

TEST(AuxiliaryTests, ParsesSeveralUniqueNumbers) {
    std::string input = "1 3 5";
    const auto result = Auxiliary::parse_number_line(input, 1, 5);
    ASSERT_TRUE(result);
    EXPECT_EQ(*result, (std::vector<int>{1, 3, 5}));
}

TEST(AuxiliaryTests, RejectsEmptyNumberLine) {
    std::string input = "  \t ";
    EXPECT_FALSE(Auxiliary::parse_number_line(input, 1, 5));
}

TEST(AuxiliaryTests, RejectsNumberOutsideRange) {
    std::string input = "1 6";
    EXPECT_FALSE(Auxiliary::parse_number_line(input, 1, 5));
}

TEST(AuxiliaryTests, RejectsDuplicateNumbers) {
    std::string input = "2 2";
    EXPECT_FALSE(Auxiliary::parse_number_line(input, 1, 5));
}

TEST(AuxiliaryTests, RejectsPartiallyNumericToken) {
    std::string input = "2a 3";
    EXPECT_FALSE(Auxiliary::parse_number_line(input, 1, 5));
}

TEST(AuxiliaryTests, RejectsNonNumericToken) {
    std::string input = "one 2";
    EXPECT_FALSE(Auxiliary::parse_number_line(input, 1, 5));
}

TEST_F(TemporaryDataDirectory, LoadsValidJsonFile) {
    write_text("sample.json", "{\"answer\":42}");
    const auto result = Auxiliary::load_json("sample.json");
    EXPECT_EQ(result.at("answer").get<int>(), 42);
}

TEST_F(TemporaryDataDirectory, ThrowsWhenJsonFileDoesNotExist) {
    EXPECT_THROW(Auxiliary::load_json("missing.json"), std::runtime_error);
}

TEST_F(TemporaryDataDirectory, ThrowsWhenJsonIsMalformed) {
    write_text("broken.json", "{not json}");
    EXPECT_THROW(Auxiliary::load_json("broken.json"), std::runtime_error);
}
