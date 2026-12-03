#include "test_support.h"
#include "allergens.h"

TEST(AllergenTests, MatchesDirectKeyword) {
    EXPECT_TRUE(Allergens::matches("milk", "milk"));
}

TEST(AllergenTests, MatchesKeywordWithoutCaseSensitivity) {
    EXPECT_TRUE(Allergens::matches("CHEDDAR CHEESE", "cheese"));
}

TEST(AllergenTests, MatchesWheatThroughFlourSynonym) {
    EXPECT_TRUE(Allergens::matches("plain flour", "wheat"));
}

TEST(AllergenTests, MatchesWheatThroughPastaSynonym) {
    EXPECT_TRUE(Allergens::matches("penne", "wheat"));
}

TEST(AllergenTests, MatchesFishThroughAnchovySynonym) {
    EXPECT_TRUE(Allergens::matches("anchovy paste", "fish"));
}

TEST(AllergenTests, MatchesMilkThroughCustardSynonym) {
    EXPECT_TRUE(Allergens::matches("custard", "milk"));
}

TEST(AllergenTests, MatchesEggThroughMeringueSynonym) {
    EXPECT_TRUE(Allergens::matches("meringue", "egg"));
}

TEST(AllergenTests, MatchesAlmondThroughMarzipanSynonym) {
    EXPECT_TRUE(Allergens::matches("marzipan", "almond"));
}

TEST(AllergenTests, DoesNotTreatEggplantAsEgg) {
    EXPECT_FALSE(Allergens::matches("eggplant", "egg"));
}

TEST(AllergenTests, DoesNotTreatCoconutMilkAsDairyMilk) {
    EXPECT_FALSE(Allergens::matches("coconut milk", "milk"));
}

TEST(AllergenTests, DoesNotTreatAlmondMilkAsDairyMilk) {
    EXPECT_FALSE(Allergens::matches("almond milk", "milk"));
}

TEST(AllergenTests, DoesNotTreatRiceFlourAsWheat) {
    EXPECT_FALSE(Allergens::matches("rice flour", "wheat"));
}

TEST(AllergenTests, DoesNotTreatBuckwheatAsWheat) {
    EXPECT_FALSE(Allergens::matches("buckwheat", "wheat"));
}

TEST(AllergenTests, DoesNotTreatPeanutButterAsButterAllergen) {
    EXPECT_FALSE(Allergens::matches("peanut butter", "butter"));
}

TEST(AllergenTests, DoesNotTreatCocoaButterAsDairyButter) {
    EXPECT_FALSE(Allergens::matches("cocoa butter", "butter"));
}

TEST(AllergenTests, DoesNotMatchUnrelatedIngredient) {
    EXPECT_FALSE(Allergens::matches("tomato", "milk"));
}

TEST(AllergenTests, EmptyIngredientDoesNotMatch) {
    EXPECT_FALSE(Allergens::matches("", "milk"));
}

TEST(AllergenTests, EmptyKeywordDoesNotMatch) {
    EXPECT_FALSE(Allergens::matches("milk", ""));
}
